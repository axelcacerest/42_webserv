# Webserv — Implementation Plan for the Audit Findings

**Companion to:** `REPORT.md` (audit of commit `ef7effd`). Every item below keeps the report's
identifier (§2.1, §3.7, §4.9 …) so the two documents cross-reference.
**Constraint respected:** no source file has been modified to produce this plan.

---

## 0. How to work through this

Tiers are ordered by *risk removed per line changed*, not by section number.

| Tier | Items | Lines | Effect if skipped |
|---|---|---|---|
| **T0 — must fix** | F1, F2, F3 | ~35 | The server can be killed, or can print `Fatal Error:` during the CGI test. Grade risk: **0**. |
| **T1 — checkbox risks** | F4 … F8 | ~25 | Lost points on *Configuration*, *Basic checks*, *Check CGI*. |
| **T2 — correctness / self-inflicted demo failures** | F9 … F13 | ~70 | Bonus dies mid-defense, dead config directive, random port, misleading start-up log. |
| **T3 — polish & defensible-as-is** | F14 … F22 | ~60 | Nothing fails; some invite awkward questions. |
| **T4 — housekeeping** | F23, F24 | file ops | Bad impression only. |

**Working method (important).** Do one fix per commit on a branch, and after *each* commit run the
short regression set in §5.1. Two of these fixes (F8, F10) change routing/CGI acceptance rules and
are the only realistic way to break something that currently works.

```bash
git checkout -b fix/pre-defense
# … one fix …
make re && ./scripts/regression.sh        # §5.1
git commit -am "fix(cgi): cap CGI output (REPORT §2.1)"
```

**Rules every patch below obeys** — do not relax them:

* C++98 only (no `auto`, no `nullptr`, no range-for, no `std::to_string`).
* No new external function outside the subject's allowed list.
* No new `read`/`write`/`recv`/`send` call site, and no loop around an existing one.
* Never check `errno` after `read`/`recv`/`write`/`send`/`accept`.
* Still exactly **one** `epoll_wait` in the whole project.
* `make` twice in a row must still print `up to date`.

---

# Tier 0 — Must fix before the defense

## F1 — Cap CGI output (`REPORT §2.1`)

**Why.** Subject: *"Your program must not crash under any circumstances (even if it runs out of
memory)."* Sheet, *Check CGI*: the evaluator is told to test with *"a script containing an infinite
loop"*. Measured: 4.78 GB RSS in 5 s; under `ulimit -v 600000` the process dies with
`Fatal Error: std::bad_alloc`.

**Files:** `includes/macros.hpp`, `srcs/cgi/srcs/CgiHandler.cpp`.

**Patch 1 — new macro** (`includes/macros.hpp`, next to `CGI_CHUNK_SIZE`):

```cpp
#ifndef MAX_CGI_OUTPUT
#define MAX_CGI_OUTPUT (10 * 1024 * 1024) /* 10 MB */
#endif
```

**Patch 2 — enforce it** (`CgiHandler.cpp:173-187`, `onReadable`):

```cpp
    int r = ::read(_out_read, buff, CGI_CHUNK_SIZE);
    if (r > 0) {
        if (_output.size() + static_cast<size_t>(r) > MAX_CGI_OUTPUT) {
            _error = true;                 // reuse the existing 502 path
            return;
        }
        _output.append(buff, r);
    } else if (r == 0) {
```

**Patch 3 — give the capacity back between keep-alive requests** (`CgiHandler.cpp:22`, `reset`):

```cpp
    std::string().swap(_output);           // was: _output.clear();
```
`clear()` keeps the capacity, so one 10 MB CGI response would hold 10 MB per idle keep-alive
connection until it closes.

**Why this is enough.** `_error = true` is already wired: `Connection::handleRead`
(`Connection.cpp:178`) sees `getHasError()`, calls `handleCgiError()` → `clearCgi()` (SIGKILL the
child, unregister both pipe fds) → `502 Bad Gateway`. No new control flow.

**Risk.** A *legitimate* CGI response larger than 10 MB now returns 502. None of the shipped scripts
comes near it; nginx behaves the same way once `fastcgi_buffers` are exhausted and no temp file is
allowed. If you prefer a bigger ceiling, 32 MB is still safe on any 42 machine.

**Answer to rehearse:** "The CGI response is buffered because I have to translate CGI headers into
HTTP headers before I can emit a status line. The buffer is bounded; past the bound the script is
killed and the client gets 502."

**Test:**
```bash
cat > www/cgi-bin/flood.py <<'EOF'
import sys
sys.stdout.write("Content-Type: text/plain\r\n\r\n"); sys.stdout.flush()
while True: print("looping " * 1000)
EOF
./webserv conf/simple.conf &                       # then, in another shell:
curl -si http://127.0.0.1:8080/cgi-bin/flood.py | head -1   # expect: HTTP/1.1 502 Bad Gateway
grep VmHWM /proc/$(pgrep -x webserv)/status                 # expect: < 60 000 kB
curl -s http://127.0.0.1:8080/ -o /dev/null -w '%{http_code}\n'  # 200: server still alive
rm www/cgi-bin/flood.py
```
Then the real proof — repeat the whole thing with the server started under a hard memory limit:
```bash
( ulimit -v 600000; ./webserv conf/simple.conf ) &
```
It must survive.

---

## F2 — Make the event loop non-terminating on any exception (`REPORT §2.1`, part 2)

**Why.** Defence in depth for the same subject clause. Today a `std::bad_alloc` (or any
`std::exception`) raised anywhere inside request handling unwinds through `EventLoop::run()` into
`main()`'s `catch`, which prints `Fatal Error:` and returns 1 — the process is gone. After F1 the
known trigger is removed; this makes the *class* of failure survivable.

**Files:** `srcs/sockets/includes/EventLoop.hpp`, `srcs/sockets/srcs/EventLoop.cpp`.

**Patch 1 — new private helper** (`EventLoop.hpp`, next to `connectionToClose`):

```cpp
  void dropConnection(int fd);
```

**Patch 2 — implementation** (`EventLoop.cpp`, next to `connectionToClose`):

```cpp
void EventLoop::dropConnection(int fd) {
    std::map<int, Connection *>::iterator it = _connections.find(fd);
    if (it == _connections.end())
        return;
    try {
        connectionToClose(*it->second);
    } catch (...) {
    }
}
```

**Patch 3 — guard the loop body** (`EventLoop.cpp:154-189`, `run`). Keep the existing body exactly
as it is; only wrap it:

```cpp
    while (g_running) {
        waitConnections();
        _unregistered_fds.clear();
        for (int n = 0; n < _nfds; ++n) {
            current_event = _events[n];
            current_fd = current_event.data.fd;
            try {
                /* ---- existing body, unchanged, from `if (_to_close.count(...))`
                        down to the closing brace of the else ---- */
            } catch (const std::exception &e) {
                std::cerr << "webserv: recovered, dropping fd " << current_fd
                          << ": " << e.what() << std::endl;
                dropConnection(current_fd);
            } catch (...) {
                std::cerr << "webserv: recovered, dropping fd " << current_fd << std::endl;
                dropConnection(current_fd);
            }
        }
        try {
            checkTimeOuts();
            closeConnection();
        } catch (const std::exception &e) {
            std::cerr << "webserv: recovered: " << e.what() << std::endl;
        }
        sweepZombies();
    }
```

**Notes.**
* The `continue` at the top of the body still works — `continue` inside `try` inside `for` continues
  the `for`. Verify by reading the diff; this is the one thing that could silently change semantics.
* Dropping the connection is what actually frees the memory: an exception thrown inside
  `_output.append()` leaves the buffer owned by the `Connection`, so it must be destroyed.
* `init()` stays **outside** the guard: a bind or `epoll_create` failure must still be fatal.

**Risk.** Very low. Do not use this to hide bugs — the message goes to `stderr`, so if it ever
prints during your own testing, investigate.

**Test:** F1's test under `ulimit -v` with F1's cap temporarily raised to 4 GB — the server must
print `webserv: recovered…` and keep serving instead of dying.

---

## F3 — The forked child must `_exit()`, never `throw` (`REPORT §2.2`)

**Why.** Presentation-fatal. `CgiHandler.cpp:129` and `:134` throw inside the child, which unwinds
the *parent's inherited stack* into `main()` and prints `Fatal Error: execve err` on the evaluator's
console — identical to a real crash. It also runs `~EventLoop()` in the child, which iterates every
live `Connection`, calls `forceKillCgi()` and `delete`s them. Harmless today only by luck.

**Files:** `srcs/cgi/srcs/CgiHandler.cpp`.

**Patch 1 — a child-only failure exit** (file scope, above `cgi_execve`):

```cpp
static void cgi_child_fail(const char *msg) {
    size_t len = 0;
    while (msg[len])
        ++len;
    ssize_t ret = ::write(STDERR_FILENO, msg, len);
    (void)ret;              /* clean with your current flags; consuming the result keeps it
                               clean if -O2/_FORTIFY_SOURCE ever turns on warn_unused_result */
    ::_exit(1);             /* _exit: no destructors, no atexit, no double flush of
                               the stdio/iostream buffers inherited from the parent */
}
```

**Patch 2 — drop the stream write from `cgi_execve`** (`CgiHandler.cpp:53-54`):

```cpp
    ::execve(pathname.c_str(), &c_argv[0], &c_env[0]);
    /* only reached on failure; the caller reports and _exit()s */
```

**Patch 3 — use it in the child** (`CgiHandler.cpp:128-134`):

```cpp
            if (chdir(rawScriptPath.c_str()) == -1) {
                cgi_child_fail("webserv: CGI chdir failed\n");
            }
        }

        cgi_execve(interp, av, env);
        cgi_child_fail("webserv: CGI exec failed\n");
```

**Risk.** None. The client-visible behaviour is unchanged: the child exits, the parent reads EOF on
an empty pipe, `isValidResponse()` is false → `502 Bad Gateway` (already verified in the audit).
`_exit` is declared in `<unistd.h>`, already included.

**Test:**
```bash
sed -i 's|cgi_paths /usr/bin/python3;|cgi_paths /usr/bin/nope;|' /tmp/t.conf   # a copy!
./webserv /tmp/t.conf &
curl -si http://127.0.0.1:8080/cgi-bin/basic_test.py | head -1   # HTTP/1.1 502 Bad Gateway
# server console must show ONLY:  webserv: CGI exec failed
# and never:                      Fatal Error: execve err
curl -s -o /dev/null -w '%{http_code}\n' http://127.0.0.1:8080/  # 200
```
Also check no stray child survives: `pgrep -P $(pgrep -x webserv)` is empty.

---

# Tier 1 — Checkbox risks

## F4 — Stop `conf/default.conf` from letting anyone delete the site (`REPORT §3.9`)

**Why.** Sheet: *"try to delete something with and without permission"*. `./webserv` with no argument
loads `conf/default.conf`, whose `location /` has no `methods` directive — and no directive means
*all* methods. `curl -X DELETE /index.html` really removes `www/static-files/index.html` (verified,
restored). You would be doing a `git checkout` in front of the evaluator.

**File:** `conf/default.conf` only — no code change.

```
    location / {
        root ./www/static-files/;
        index index.html;
        autoindex on;
        methods GET;                 # <-- add
    }

    location /cgi-bin {
        root ./www/cgi-bin;
        cgi_extensions .sh;
        cgi_paths /usr/bin/bash;
        autoindex off;
        methods GET POST;            # <-- add
    }
```
`location /upload` already declares `methods GET POST DELETE;` — that is where the evaluator should
do the "with permission" delete, and it must stay as it is.

**Do not** change the code default ("no `methods` ⇒ all allowed") — that is nginx's behaviour
(nginx has no such directive at all) and it is the honest answer if you are asked. The exposure is
purely that *your shipped config* did not use it.

**Sweep every config** for the same hole:
```bash
grep -L methods conf/*.conf                    # files with no methods directive at all
awk '/location/{loc=$0; m=0} /methods/{m=1} /}/{if(loc&&!m) print FILENAME": "loc; loc=""}' conf/*.conf
```
Add `methods GET;` to every read-only location in every config you intend to demo.

**Test:** `curl -X DELETE -o /dev/null -w '%{http_code}\n' http://127.0.0.1:8080/index.html` → `405`
with an `Allow: GET` header, and `www/static-files/index.html` still exists.

---

## F5 — Missing 3xx reason phrases, and `return` accepts non-redirect codes (`REPORT §3.5`)

**Why.** Sheet: *"if any status code is wrong, don't give any related points."* `return 307 /;`
currently emits `HTTP/1.1 307 Unknown`. And `Tokenizer::parseReturn` accepts `[300, 400]`, so
`return 400 /x;` produces a `400 Bad Request` **carrying a `Location:` header**.

**Files:** `srcs/http/includes/StatusCodes.hpp`, `srcs/http/srcs/StatusCodes.cpp`,
`srcs/config/srcs/Tokenizer.cpp`.

**Patch 1 — enum** (`StatusCodes.hpp`, 3xx block):

```cpp
    // 3xx Redirection
    STATUS_MULTIPLE_CHOICES = 300,
    STATUS_MOVED_PERMANENTLY = 301,
    STATUS_FOUND = 302,
    STATUS_SEE_OTHER = 303,
    STATUS_NOT_MODIFIED = 304,
    STATUS_USE_PROXY = 305,
    STATUS_TEMPORARY_REDIRECT = 307,
    STATUS_PERMANENT_REDIRECT = 308,
```

**Patch 2 — phrases** (`StatusCodes.cpp:11-14`):

```cpp
    codes[STATUS_MULTIPLE_CHOICES] = "Multiple Choices";
    codes[STATUS_MOVED_PERMANENTLY] = "Moved Permanently";
    codes[STATUS_FOUND] = "Found";
    codes[STATUS_SEE_OTHER] = "See Other";
    codes[STATUS_NOT_MODIFIED] = "Not Modified";
    codes[STATUS_USE_PROXY] = "Use Proxy";
    codes[STATUS_TEMPORARY_REDIRECT] = "Temporary Redirect";
    codes[STATUS_PERMANENT_REDIRECT] = "Permanent Redirect";
```

**Patch 3 — restrict `return`** (`Tokenizer.cpp:237`):

```cpp
  if (!Utils::isNumber(number) || !Utils::safeStrToInt(number, ret_code) ||
      (ret_code != 301 && ret_code != 302 && ret_code != 303 &&
       ret_code != 307 && ret_code != 308))
    throw ConfigException("Invalid return code (allowed: 301, 302, 303, 307, 308)");
```

**Known side effect — check this before you commit.** `conf/broken.conf` contains
`return 305 /patata;` and `return 304 /returneado;`. Both become fatal config errors. That file is
deliberately broken, so this is an improvement — but re-read it after the change so you can say what
it now rejects and why.

**Test:** add a temporary `location /r307 { return 307 /; }` and check
`curl -si … | head -1` → `HTTP/1.1 307 Temporary Redirect`; repeat for 303 and 308; verify
`return 400 /x;` is now rejected with exit status 1.

---

## F6 — Directory with no index and `autoindex off` must be 403 (`REPORT §3.6`)

**Why.** The resource exists; listing it is refused. nginx returns `403 Forbidden`. Your own comment
at `Router.cpp:317` says `// d. Else return 403` — the code returns `STATUS_NOT_FOUND`.

**File:** `srcs/router/srcs/Router.cpp:318-319`.

```cpp
    //    d. Else return 403
    result.type = HandlerResult::ERROR_PAGE;
    result.error_code = STATUS_FORBIDDEN;      // was STATUS_NOT_FOUND
```

**Risk.** One behaviour change: `GET /cgi-bin/` on `conf/default.conf` (which has `autoindex off`
and no index) now returns 403 instead of 404. That is the correct answer.

**Test:** `mkdir www/static-files/noidx` with `autoindex off` on that location →
`curl -o /dev/null -w '%{http_code}\n' …/noidx/` → `403`.

---

## F7 — `HEAD` must be allowed wherever `GET` is (`REPORT §3.7`)

**Why.** `curl -I` is a reflex for many evaluators. Today `Location::setMethod` *rejects the word
HEAD* (`methods GET HEAD;` is a fatal config error) and `isMethodAllowed` refuses HEAD on any
location that declares a method list. With `conf/simple.conf` — your best demo config —
`curl -I http://localhost:8080/` returns **405**. After F4, `conf/default.conf` would get the same
problem.

**File:** `srcs/config/srcs/Location.cpp`.

**Patch 1 — accept the token** (`Location.cpp:121-124`):

```cpp
void  Location::setMethod(std::string str)
{
  if (str != "GET" && str != "POST" && str != "DELETE" && str != "HEAD")
    throw ConfigException("Invalid method");
```

**Patch 2 — implicit HEAD** (`Location.cpp:229-239`):

```cpp
bool Location::isMethodAllowed(const std::string& method) const {
	if (_methods.empty()) {
		return true;
	}
	for (std::vector<std::string>::const_iterator it = _methods.begin(); it != _methods.end(); ++it) {
		if (*it == method) {
			return true;
		}
	}
	// RFC 7231 §4.3.2: HEAD is GET without a body. Anywhere GET is allowed, HEAD is too.
	if (method == "HEAD") {
		for (std::vector<std::string>::const_iterator it = _methods.begin(); it != _methods.end(); ++it) {
			if (*it == "GET") {
				return true;
			}
		}
	}
	return false;
}
```

**Patch 3 (optional, 4 lines) — advertise it in `Allow`** (`Connection.cpp:88-95`): when the method
list contains `GET` but not `HEAD`, append `, HEAD` to the `Allow` header string.

**Nothing else is needed.** `Router::route` already whitelists HEAD (`Router.cpp:129`) and falls
into the `STATIC_FILE` branch for it; `Connection::handleResponse` already emits headers only
(`serializeHeaders()`), and `applyDefaultHeaders()` computes `Content-Length` from the loaded body —
which is exactly what RFC 7231 requires for HEAD.

**Test:**
```bash
curl -sI http://127.0.0.1:8080/            | head -1   # 200, on simple.conf and default.conf
curl -sI http://127.0.0.1:8080/index.html  | grep -i content-length   # non-zero, no body
curl -sI -X HEAD http://127.0.0.1:8080/upload/         # 200 (GET is allowed there)
# and a location with `methods POST;` must still answer 405 to HEAD
```
Also confirm `methods GET HEAD;` now parses.

---

## F8 — A malformed CGI response must be 502, not `200 OK` with an empty body (`REPORT §3.1`)

**Why.** Sheet: *"You need to test with files containing errors … an error should be visible in case
of a problem."* `www/cgi-bin/bad_header.py` prints one header-less line and exits 1; the trailing
`\n` from `print()` makes `\n\n`, so `isValidResponse()` accepts it, no line has a colon, no header
survives, and the client is told `200 OK / Content-Length: 0`. A broken CGI reported as a success.

**File:** `srcs/cgi/srcs/CgiHandler.cpp:404-419`.

```cpp
bool CgiHandler::isValidResponse() const
{
    if (_output.empty())
        return false;

    size_t headerEnd = _output.find("\r\n\r\n");
    if (headerEnd == std::string::npos)
        headerEnd = _output.find("\n\n");
    if (headerEnd == std::string::npos)
        return false;

    // RFC 3875 §6.2: the script must emit at least one syntactically valid
    // header field (Content-Type, Status or Location) before the blank line.
    std::string headerPart = _output.substr(0, headerEnd);
    size_t start = 0;
    while (start <= headerPart.length()) {
        size_t end = headerPart.find('\n', start);
        if (end == std::string::npos)
            end = headerPart.length();
        std::string line = headerPart.substr(start, end - start);
        if (!line.empty() && line[line.length() - 1] == '\r')
            line.erase(line.length() - 1);
        size_t colon = line.find(':');
        if (colon != std::string::npos && colon > 0 &&
            line.find_first_of(" \t") > colon) {   // no whitespace inside the field name
            return true;
        }
        start = end + 1;
    }
    return false;
}
```

**Risk — the one fix here that can break something that works.** Any CGI whose first block of output
is not a real header block now gets 502. **Before committing, run every shipped script:**

```bash
for s in www/cgi-bin/*.py www/cgi-bin/*.sh; do
  printf '%-40s ' "$s"
  curl -s -o /dev/null -w '%{http_code}\n' "http://127.0.0.1:8080/cgi-bin/$(basename $s)"
done
```
Everything except the deliberately broken ones must still be 200/302. If you use the official
`cgi_tester`, run it too — it emits proper headers, but verify rather than assume.

**Deliberately *not* doing (be ready to explain).** Checking the child's exit status. `killCgi()`
discards `waitpid`'s status and `sweepZombies()` does a blanket `waitpid(-1, NULL, WNOHANG)` each
cycle, so the exit status is racy — the sweep can reap the child before you look. Making it reliable
means tracking pids and removing the blanket sweep: real work, small payoff. Your answer: *"I judge
the response, not the exit status — a CGI that produced a valid response and then exited non-zero
still produced a valid response; one that produced nothing usable gets 502."*

**Test:** `curl -si …/cgi-bin/bad_header.py | head -1` → `HTTP/1.1 502 Bad Gateway`, and the custom
`502` error page from `conf/default.conf` is served.

---

# Tier 2 — Correctness and self-inflicted demo failures

## F9 — Locations must inherit the server's `cgi_timeout` (`REPORT §3.4`)

**Why.** `cgi_timeout 42;` in `conf/simple.conf` is dead: `Location::setDefaultCGITimeout()` stamps
the hard-coded 5 s onto every location at parse time, and `Connection::processReadyRequest` always
prefers the location value (routing guarantees a location matched). Measured 4.6 s against a
configured 42 s. A directive your parser accepts and then ignores is worse than no directive.

**Files:** `Location.hpp`, `Location.cpp`, `Server.hpp`, `Server.cpp`, `Tokenizer.cpp`.

**Patch 1 — `Location.hpp`:** add `bool _has_cgi_timeout;` after `_cgi_timeout`, and change the
signature to `void setDefaultCGITimeout(long inherited);`

**Patch 2 — `Location.cpp`:**
* constructor init list: `… _cgi_timeout(0), _has_cgi_timeout(false)`
* `operator=`: add `this->_has_cgi_timeout = copy._has_cgi_timeout;`
* `setCGITimeout` (line 40): duplicate check becomes `if (_has_cgi_timeout)`, and set
  `_has_cgi_timeout = true;` after a successful parse.
* replace `setDefaultCGITimeout`:
```cpp
void  Location::setDefaultCGITimeout(long inherited)
{
  if (_has_cgi_timeout == false)
    _cgi_timeout = inherited;
}
```

**Patch 3 — `Server.hpp` / `Server.cpp`:** new method, called once the whole `server { }` block is
parsed (so a `cgi_timeout` written *after* the location blocks is still honoured):
```cpp
void  Server::propagateCgiTimeout(void)
{
  for (size_t i = 0; i < _locations.size(); i++)
    _locations[i].setDefaultCGITimeout(_cgi_timeout);
}
```

**Patch 4 — `Tokenizer.cpp`:**
* `setLocationValues` (line 316): **remove** `location.setDefaultCGITimeout();`
* `setServerDefaults` (line 184): append `server.propagateCgiTimeout();` **after**
  `server.setDefaultCGITimeout();` so the server value is already resolved to `CGI_TIMEOUT_S` when
  it is pushed down.

Precedence after the fix: `location cgi_timeout` → `server cgi_timeout` → `CGI_TIMEOUT_S` (5 s).
`Connection.cpp:64` needs no change.

**Interaction with F1 — do them in this order.** Raising the effective timeout to 42 s multiplies
the damage an unbounded CGI could do, so F1 must already be in place. It is (Tier 0).

**Test:**
```bash
time curl -si http://127.0.0.1:8080/cgi-bin/timeout_test.py | head -1   # 504 after ~42 s
# then add `cgi_timeout 2;` inside location /cgi-bin -> 504 after ~2 s
# then remove both -> 504 after ~5 s
```

---

## F10 — A CGI script must never be treated as an upload target (`REPORT §3.8`)

**Why.** `Router::route` handles `POST` + `hasUpload()` at step 5, *before* the CGI dispatch at
step 6. If a location declares both `upload_dir` and `cgi_extensions`, `POST /cgi-bin/x.py`
**overwrites the script with the request body** and answers `201 Created`. Your shipped configs keep
the two apart, but the evaluation guidelines let the evaluator edit the config file.

**File:** `srcs/router/srcs/Router.cpp`.

Move the CGI-detection block (currently lines 209-221) so it runs **before** step 5, then gate the
upload branch on it:

```cpp
  // Step 4.5: is this URI a CGI script? (must be decided before the upload branch,
  // otherwise a POST to a script would overwrite the script with the request body)
  std::string requestUri = request.getPath();
  std::string cleanUri = requestUri;
  std::string cgiPathInfo = "";
  std::map<std::string, std::string> cgis = loc->getCgis();
  std::string cgiExt;

  if (loc->isCgi()) {
    cgiExt = findCgiExtension(requestUri, cgis);
    if (!cgiExt.empty()) {
      cgiPathInfo = splitCgiPathInfo(requestUri, cgiExt, cleanUri);
    }
  }

  // Step 5: Handle POST upload specifically
  if (request.getMethod() == "POST" && loc->hasUpload() && cgiExt.empty()) {
    …unchanged…
  }

  // Step 6: Resolve filesystem path
  std::string fs_path = resolvePath(cleanUri, *loc, config);
```
(The five declarations move up; step 6 keeps only the `resolvePath` call. Nothing else changes.)

**Risk.** None for the shipped configs — `cgiExt` is empty on every non-CGI location, so the upload
branch behaves exactly as before.

**Test:** temporarily add `upload_dir ./www/upload/files;` to `location /cgi-bin` in a *copy* of
`simple.conf`:
```bash
curl -si -X POST --data "x=1" http://127.0.0.1:8080/cgi-bin/basic_test.py | head -1  # 200, script ran
ls www/upload/files/            # basic_test.py must NOT appear
md5sum www/cgi-bin/basic_test.py  # unchanged
```

---

## F11 — Stop the session bonus from destroying itself (`REPORT §3.3`)

**Why.** `Connection::handleResponse()` mints a session for **every** response without a valid
`session_id` cookie — including 404s, 405s and every static hit. A cookie-less client (siege, `ab`,
a `curl` loop, the 42 tester) inserts one entry per request: measured 4 272 → 10 496 kB over 50 000
requests, and once `MAX_SESSIONS` is reached **`createSession()` returns `""` and the server stops
issuing cookies entirely for the next hour**. If the evaluator sieges before your cookie demo, the
bonus silently does nothing.

**Files:** `srcs/sockets/includes/Connection.hpp`, `srcs/sockets/srcs/Connection.cpp`,
`srcs/http/includes/SessionManager.hpp`, `srcs/http/srcs/SessionManager.cpp`.

### Part A — mint a session only where it means something

The only consumers are the CGI scripts (`www/cgi-bin/cookie_clicker.py` and `session.py` both read
`HTTP_COOKIE` and expect `session_id`). So bind session creation to CGI dispatch.

`Connection.hpp` — new member:
```cpp
  bool _wants_session;
```
`Connection.cpp`:
* constructor init list: `…, _read_closed(false), _wants_session(false)`
* `reset()`: `_wants_session = false;`
* `processReadyRequest()`, inside the `res.type == HandlerResult::CGI_EXECUTE` branch (after
  `_cgi.start()` succeeds): `_wants_session = true;`
* `handleResponse()` (line 102-112):
```cpp
	if (_write_offset == 0 && _write_buff.empty()) {
		if (_wants_session) {
			std::string sessionId = _req.getCookie("session_id");
			if (!SessionManager::getInstance().isValidSession(sessionId)) {
				sessionId = SessionManager::getInstance().createSession();
				if (!sessionId.empty()) {
					std::string cookieStr = "session_id=" + sessionId +
						"; Path=/; HttpOnly; SameSite=Strict; Max-Age=3600";
					_res.addSetCookie(cookieStr);
				}
			}
		}
```
Note the existing `isValidSession()` call also *refreshes* the expiry of a valid session, so
returning visitors are still touched — but only on the CGI path, where it matters.

**Consequence to state out loud:** `curl -i http://host/` no longer returns `Set-Cookie`;
`curl -i http://host/cgi-bin/cookie_clicker.py` does. That is the correct demo anyway, and RSS stays
flat under siege on `/`.

### Part B — do not reopen `/dev/urandom` per session

`SessionManager.hpp` — add `#include <fstream>` and a member `std::ifstream _urandom;`
(`std::ifstream` is non-copyable; the existing `operator=` copies only `_sessions` and
`_lastCleanup`, and the copy-ctor delegates to it, so this still compiles — verify).

`SessionManager.cpp:41-50`:
```cpp
	char buffer[16];

	if (!_urandom.is_open()) {
		_urandom.open("/dev/urandom", std::ios::in | std::ios::binary);
		if (!_urandom.is_open())
			return "";
	}
	if (!_urandom.read(buffer, 16)) {
		_urandom.close();
		return "";
	}
```

### Part C (optional, 6 lines) — never go silent when full

In `createSession()`, if the table is still full after `cleanup(true)`, evict the entries with the
earliest expiry instead of returning `""`. With Part A this is unreachable in practice, but it turns
a silent feature-death into a bounded LRU.

**Test:**
```bash
siege -b -t20S -c 25 http://127.0.0.1:8080/ >/dev/null 2>&1
grep VmRSS /proc/$(pgrep -x webserv)/status         # must be ~flat vs. before the run
curl -si http://127.0.0.1:8080/cgi-bin/cookie_clicker.py | grep -i set-cookie   # still present
# and the counter must still increment across two requests with -b/-c cookie jar
```

---

## F12 — Reject a `server { }` block with no `listen` (`REPORT §3.10`)

**Why.** `_listen` defaults to `0`, and port 0 tells `bind()` "any free port": the server silently
binds an ephemeral port (`Listening on http://0.0.0.0:0`, actually `44579`). It also defeats the
duplicate-`listen` detection, since port 0 never collides.

**File:** `srcs/config/srcs/Tokenizer.cpp:184-189`.

```cpp
void  Tokenizer::setServerDefaults(Server &server)
{
  if (server.getListen() == 0)
    throw ConfigException("Missing listen directive in server block");
  server.setDefaultSize();
  server.setDefaultCGITimeout();
  server.propagateCgiTimeout();      // from F9
  server.setDefaultIdleTimeout();
}
```
`setListen` already rejects ports outside `[1, 65535]`, so `0` is unambiguously "never set".

**Why reject rather than default to 80.** Defaulting to 80 needs root, so it fails to bind on a 42
machine and you are back to explaining a partial failure. Rejecting is the answer you can defend in
one sentence: *"a server block that does not say where to listen is not a server."*

**Known side effect:** `conf/broken.conf` ends with a trailing empty `server {}` and will now be
rejected — correct for a file with that name, but re-read it and know what it rejects.
`conf/404.conf` is already invalid for another reason (missing `;`).

**Test:** `printf 'server { location / { root ./www/static-files/; } }' > /tmp/nl.conf &&
./webserv /tmp/nl.conf; echo $?` → clear message, exit `1`.

---

## F13 — "Listening on …" must be printed only after a successful bind (`REPORT §3.11`)

**Why.** `main.cpp:44` announces every configured server *before* `EventLoop::init()` tries to bind.
When a port is taken you get "Listening on 8080", then a bind error, and the process keeps running
with a **partial** configuration (9099 serves, 8080 does not). This is precisely the sheet's
question: *"Launch multiple servers with common ports. Does it work? If it does, ask why the server
should work if one of the configurations isn't functional."*

**Files:** `srcs/main.cpp`, `srcs/sockets/srcs/EventLoop.cpp`.

**Patch 1 — `main.cpp:42-45`:** drop the print, keep the pointer collection.
```cpp
        for (size_t i = 0; i < servers.size(); ++i) {
            server_ptrs.push_back(&servers[i]);
        }
```

**Patch 2 — `EventLoop::init()` (`EventLoop.cpp:54-68`):** print after the socket is bound,
listening *and* registered in epoll; make a failed bind fatal.
```cpp
        if (listener->setup()) {
            int fd = listener->getServerSocket();
            _listeners.push_back(listener);
            _server_sockets[fd] = config;

            struct epoll_event ev;
            ::memset(&ev, 0, sizeof(ev));
            ev.events = EPOLLIN;
            ev.data.fd = fd;
            if (::epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, fd, &ev) < 0) {
                throw std::runtime_error(std::string("epoll_ctl error: ") + ::strerror(errno));
            }
            std::cout << "Listening on http://" << config->getHost()
                      << ":" << config->getListen() << std::endl;
        } else {
            delete listener;
            std::stringstream err;
            err << "cannot bind " << config->getHost() << ":" << config->getListen();
            throw std::runtime_error(err.str());
        }
```
The `if (_listeners.empty()) throw` at line 71-73 becomes unreachable — keep it as a belt-and-braces
guard for an empty config, or leave it, but do not remove the `No listeners.` message without
checking nothing depends on it.

**Policy choice — decide and be able to state it.** This patch makes *any* failed bind fatal
("all-or-nothing"). The alternative (keep serving what bound, print a loud warning) is also
defensible but leaves you explaining a half-working server. Pick all-or-nothing; the one-sentence
answer is: *"I refuse a configuration I cannot honour completely — a half-bound server lies to the
operator."*

**Test:**
```bash
./webserv conf/multi_server.conf &            # holds 8080/8081
./webserv conf/simple.conf; echo $?           # Fatal Error: cannot bind 0.0.0.0:8080 / exit 1
                                              # and NO "Listening on" line before it
```

---

# Tier 3 — Polish; each is defensible as-is, but cheap to remove

| ID | Report | Change | File(s) |
|---|---|---|---|
| **F14** | §4.1 | **HTTP/1.0 defaults to close.** In `handleResponse()`, before serialising: if `_req.getVersion() == "HTTP/1.0"` and the request's `Connection` header (lower-cased) is not `keep-alive`, `_res.setHeader("Connection", "close")`. `handleWrite` already closes on that header, so a 1.0 client reading to EOF stops waiting for the 65 s idle timeout. Put it in `handleResponse` (not `processReadyRequest`) so CGI responses are covered too. | `Connection.cpp` |
| **F15** | new | **Case-insensitive `Connection` comparison.** `Connection.cpp:96` and `:204` compare `_req.getHeader("Connection") == "close"` exactly. A client sending `Connection: Close` (or `close, TE`) is not honoured. Lower-case the value with `HttpUtils::toLowerStr` before comparing — or better, add `Request::wantsClose()` and use it in both places. | `Connection.cpp`, `Request.*` |
| **F16** | §4.9 | `Set-cookie:` → `Set-Cookie:` — one character, `HttpResponse::emitHead` line 144. | `HttpResponse.cpp` |
| **F17** | §4.12 | **Empty header name.** `Request::processHeaderLine` accepts a line starting with `:` and stores an entry under the empty key. Add `if (colonPos == 0) { _statusCode = 400; _state = STATE_ERROR; return false; }` right after the `npos` check. | `Request.cpp:126` |
| **F18** | §4.13 | **`size_t` truncation.** `Server::setListen` line 142-145: `int dots = value.rfind(':'); if ((unsigned long)dots != std::string::npos)`. Change to `size_t dots = value.rfind(':'); if (dots != std::string::npos)` and drop the cast. Works today only by accident of 64-bit truncation. | `Server.cpp` |
| **F19** | §3.2 | **Halve the peak memory of a large static file.** `setBodyFromFile` copies the file twice (stringstream → `str()`); `serialize()` copies again into `_serialized`; `handleResponse` copies once more into `_write_buff`. Measured `VmHWM` 882 MB for a 300 MB file. Cheapest real win: size the string from `seekg`/`tellg` and `file.read(&_body[0], size)` (contiguity of `std::string` is guaranteed only from C++11 but holds on libstdc++), then in `handleResponse` use `_write_buff.swap(...)` instead of assignment. Do **not** attempt streaming-from-fd before the defense — it touches the event loop. | `HttpResponse.cpp`, `Connection.cpp` |
| **F20** | §4.3 | **Pipelining after a client half-close.** `handleWrite` returns `false` on `_read_closed` before re-feeding the parser, so requests already buffered in `_rawBuffer` (which survives `reset()`) are dropped. Fix: save `_read_closed` before `reset()` (which clears it), re-`feed("")`, and close only if no further complete request materialised. Very low impact — a normal client never hits it. | `Connection.cpp:203-215` |
| **F21** | §4.4 | **`accept()` spin on EMFILE.** With `ulimit -n 64` the listener stays readable and `accept` keeps failing (~6 s of CPU; full recovery, no crash). You cannot check `errno` after `accept`, so the portable fix is the reserved-descriptor trick: open `/dev/null` at start-up, and when `accept` fails, close the spare, `accept`, close the client, reopen the spare. Only worth it if you have time. | `EventLoop.cpp`, `ListenSocket.cpp` |
| **F22** | §4.2 | **`Expect: 100-continue`** is not answered (curl waits 1 s, then sends anyway). Implementing it correctly means emitting an interim response ahead of the real one through the single `_write_buff`. **Recommendation: do not implement.** Answer: *"I do not send interim responses; the client's 1-second fallback path is exercised and the request completes correctly."* | — |

---

# Tier 4 — Housekeeping (do this last, it is free)

## F23 — Delete dead files (`REPORT §4.6`)

```bash
git rm srcs/config/srcs/main.cpp   # a SECOND main(), not compiled, with all-caps dev notes:
                                   # "I LIMITED RETURN CODES ... IDK IF THAT MIGHT BE RIGHT"
git rm srcs/http/Makefile          # leftover test Makefile referencing http_tests/ and srcs/main.cpp
```
Neither is in the build (`Makefile` lists sources explicitly), so `make re` is unaffected — confirm
anyway. Then grep for any remaining shouty note: `grep -rn "IDK\|TODO\|FIXME\|XXX" srcs/ includes/`.

## F24 — Repair or remove the broken demo configs (`REPORT §4.7`)

`conf/complex_one_server.conf` and `conf/working_longer_test_conf.conf` reference `./www/uploads`,
`./www/files`, `./www/protected` and `www/errors/{400,403,405,408,411,413,500,504,505}.html` — none
of which exist, so uploads there fail with `500`.

Choose one:
* **Delete them** (zero risk, and the five verified configs cover every feature), or
* **Repair them**: `mkdir -p www/uploads www/files www/protected` and create the missing error pages
  (copy `www/errors/404.html` and edit the code/title in each).

Verify whatever you keep:
```bash
for f in conf/*.conf; do ./webserv "$f" & sleep 0.4; \
  curl -s -o /dev/null -w "$f -> %{http_code}\n" http://127.0.0.1:8080/; pkill -x webserv; done
```

**Also (mandatory, yours):** `README.md` — first line in italics *"This project has been created as
part of the 42 curriculum by …"*, then **Description**, **Instructions** and **Resources**, the last
stating how AI was used and for which parts.

---

# 5. Verification

## 5.1 Short regression set — run after every commit

```bash
make re                                    # zero warnings, -Wall -Wextra -Werror -std=c++98
make && make | grep -q 'up to date'        # no relink
./webserv conf/simple.conf &
curl -s  -o /dev/null -w 'GET /            %{http_code}\n' http://127.0.0.1:8080/
curl -sI -o /dev/null -w 'HEAD /           %{http_code}\n' http://127.0.0.1:8080/
curl -s  -o /dev/null -w 'GET  404         %{http_code}\n' http://127.0.0.1:8080/nope
curl -s  -o /dev/null -w 'GET  cgi         %{http_code}\n' http://127.0.0.1:8080/cgi-bin/basic_test.py
curl -s  -o /dev/null -w 'POST cgi         %{http_code}\n' -X POST --data 'a=1' http://127.0.0.1:8080/cgi-bin/basic_test.py
curl -s  -o /dev/null -w 'POST upload      %{http_code}\n' -X POST --data-binary @Makefile http://127.0.0.1:8080/upload/rt.txt
curl -s  -o /dev/null -w 'DELETE upload    %{http_code}\n' -X DELETE http://127.0.0.1:8080/upload/rt.txt
curl -s  -o /dev/null -w 'redirect         %{http_code}\n' http://127.0.0.1:8080/old-page
curl -s  -o /dev/null -w 'traversal        %{http_code}\n' --path-as-is http://127.0.0.1:8080/../../etc/passwd
printf 'FOO / HTTP/1.1\r\nHost: x\r\n\r\n' | timeout 2 nc 127.0.0.1 8080 | head -1     # 501
printf 'GET / HTTP/1.1\r\n\r\n'            | timeout 2 nc 127.0.0.1 8080 | head -1     # 400
pkill -x webserv
```
Expected: `200 200 404 200 200 201 204 301 403 501 400`.

## 5.2 Full set — run once when all the fixes are in

1. **valgrind**, both workloads from `REPORT §5.2`:
   `valgrind --leak-check=full --show-leak-kinds=all --track-fds=yes ./webserv conf/simple.conf`
   → `in use at exit: 0 bytes`, `ERROR SUMMARY: 0`, fds back to 4.
2. **siege** `-b -t60S -c 50` on `/` → 100.00 % availability, **flat RSS** (this is now also the
   test for F11: RSS must no longer climb).
3. **The F1 memory test under `ulimit -v 600000`** — the single most important run. Server survives.
4. **CGI matrix**: every script in `www/cgi-bin/`, plus the infinite-loop script, plus the
   infinite-output script, plus a bad interpreter path, plus `bad_header.py` → 502.
5. **Every config in `conf/`** starts (or is rejected with a clear message and exit 1).
6. **Browser**: `www/full-pages/page3/` renders completely; autoindex, redirect, 404 page all fine.
7. **fd hygiene**: `ls /proc/$(pgrep -x webserv)/fd | wc -l` back to 5 after each scenario;
   `pgrep -P $(pgrep -x webserv)` empty.
8. **Re-read the whole diff** — `git diff main` — before the defense. You must be able to explain
   every line of it, because you will be asked about the code you are showing.

## 5.3 Order of commits (final)

```
1  F3   child _exit                      (2 lines, zero risk)
2  F1   cap CGI output                   (8 lines)  ─┐ the two that
3  F2   event-loop exception guard       (25 lines) ─┘ remove the grade-0 risk
4  F4   conf/default.conf methods        (config only)
5  F6   403 for listing-disabled dir     (1 line)
6  F5   3xx reason phrases + return set  (12 lines)
7  F7   HEAD                             (12 lines)
8  F8   CGI response validation          (25 lines)  <- re-run every CGI script
9  F9   cgi_timeout inheritance          (20 lines)
10 F10  CGI before upload                (moves a block)  <- re-run upload + CGI tests
11 F11  session minting + urandom        (25 lines)
12 F12  reject server without listen     (2 lines)
13 F13  print after bind, fatal partial  (15 lines)
14 F14…F20 polish, as time allows
15 F23, F24 housekeeping + README
```

---

# 6. Explicitly *not* changing — and the sentence to say

| Finding | Decision | Your answer |
|---|---|---|
| §4.8 `remove`, `getcwd`, `time`/`gmtime`/`strftime`, `ifstream` outside the allowed list | Keep | "The list covers network and process primitives. `unlink`/`remove` is unavoidable for DELETE, `Date` needs a clock, and static files are read with `ifstream` — none of them touch a socket or bypass the multiplexer." |
| §4.10 `PATH_INFO` set to the script URI when there is no extra path | Keep | "Non-RFC on purpose, for the 42 tester. The comment in the code says so. RFC-correct would be an empty `PATH_INFO` with `SCRIPT_NAME` carrying the script." |
| §4.11 epoll ⇒ Linux-only | Keep | "The subject allows epoll and the tester ships as `ubuntu_tester`." **Defend on Linux.** |
| §4.14 `buildDeleteResponse` checks `access(W_OK)` on the file, not the directory | Keep | "Stricter than POSIX: I refuse to delete a file the caller could not write. It never deletes something it should not." |
| §4.5 siege ~95 % on a redirect URL | Keep | "siege resolves a relative `Location: /page` against port 80 and reports 'connection refused'. With an absolute Location the identical run is 100.00 %; curl follows the chain to 200." Have `REPORT §4.5` open. |
| §3.1 CGI exit status | Keep | See F8 — the `waitpid(-1)` sweep makes it racy; the response is judged, not the status. |
| §4.2 `100-continue` | Keep | See F22. |
| "no `methods` ⇒ all methods allowed" | Keep | "nginx has no `methods` directive at all; restricting is opt-in. My configs opt in." (F4 makes this true.) |

---

# 7. Budget

| Tier | Realistic time |
|---|---|
| T0 (F1-F3) | 45 min including the `ulimit` test |
| T1 (F4-F8) | 1 h 30 — most of it re-running every CGI script after F8 |
| T2 (F9-F13) | 2 h — F9 and F11 touch several files |
| T3 (F14-F22) | 2 h if you do all of them; F14-F18 alone are ~30 min |
| T4 + full verification | 1 h 30 (+ README) |

**If you only have one hour: F3, F1, F2, F4, F6.** That removes both grade-0 risks, stops the
evaluator from deleting your homepage, and fixes the wrong status code — five changes, under 50
lines, and each one is independently testable.
