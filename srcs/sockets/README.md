# Sockets & Event Loop Module

Server network core. Creates listening sockets, manages connections with `epoll` (or equivalent), and moves bytes between clients and the server without ever blocking.

---

## Scope

This module **only handles network I/O**. It doesn't know what HTTP is, doesn't parse headers, and doesn't look for files on disk. Its job is to: accept connections, read bytes when they arrive, deliver those bytes to the parser, and send responses when they are ready and the socket allows it.

## Responsibilities

**Startup:**
- Receive the list of `host:port` from the configuration.
- For each pair, create a TCP socket with `socket()`, configure `SO_REUSEADDR` with `setsockopt()`, perform `bind()` and `listen()`.
- Set each socket to non-blocking mode with `fcntl(fd, F_SETFL, O_NONBLOCK)`.
- Register each listening socket in `epoll` for reading.

**Event Loop (main loop):**
- Call `epoll_wait()` in an infinite loop.
- If the event is on a **listening socket** → `accept()` the new connection, set it to non-blocking, register it in `epoll`.
- If the event is **reading** on a client socket → `recv()` and accumulate in that client's buffer.
- If the event is **writing** on a client socket → `send()` the pending response (partial if it's large).
- If the event is **disconnection or error** → clean up resources, close FD, unregister from `epoll`.

**Client Management:**
- Each active connection has an associated state: read buffer, write buffer, timestamp of last activity.
- Implement timeout: if a client doesn't send anything in X seconds, close it.

## The flow of a complete request

```
Client connects
       │
  accept() → new FD → register in epoll (EPOLLIN)
       │
  epoll says: FD ready to read
       │
  recv() → accumulate in read buffer
       │
  Request complete? → deliver bytes to parser (external module)
       │
  Parser returns HttpRequest → handler generates HttpResponse (external module)
       │
  Copy response to write buffer → register interest in EPOLLOUT
       │
  epoll says: FD ready to write
       │
  send() → if everything was sent, return to EPOLLIN (keep-alive) or close
```

## Interface with the rest of the server

This module needs to communicate with two external pieces:

- **Config** — At startup, it asks for the list of `host:port` to know which sockets to create.
- **Parser + Handler** — When it has a complete request in the buffer, it delivers it for processing and receives back a ready-to-send response.

The exact mechanism (callbacks, function pointers, or simply calling functions directly) will be defined during integration. For now, design the event loop so that it's easy to "plug in" the processing logic later.

## Critical rules from the subject

- **Never** read or write to a socket without `epoll`/`poll` confirming it is ready. Doing so results in a score of 0.
- **Never** check `errno` after `read`/`write` to adjust behavior. This is explicitly forbidden.
- **Single `epoll`** for everything: listening sockets, client sockets, and later, CGI pipes. Multiple instances are not allowed.
- FDs for **regular files on disk** are exempt from `epoll`. They can be read/written directly.
- The server **must never block**. If a slow or malicious client sends data drop by drop, other clients must still be served.

## Signals

Capture at least `SIGPIPE` (ignore it; `send()` on a closed socket should not crash the server). Consider `SIGINT` for a clean shutdown.

## Key concepts to master

- BSD sockets API: `socket`, `bind`, `listen`, `accept`, `recv`, `send`, `close`.
- `epoll`: `epoll_create`, `epoll_ctl` (ADD/MOD/DEL), `epoll_wait`, `struct epoll_event`.
- Non-blocking I/O: what happens when `recv` returns -1 with `EAGAIN`/`EWOULDBLOCK`.
- The Reactor pattern: one thread, one multiplexer, multiple clients.
- Beej's Guide to Network Programming (mandatory reading).
