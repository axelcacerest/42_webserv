# HTTP Module

HTTP request parser and response builder. Takes raw text received from sockets and converts it into structured data. Also builds well-formed HTTP response text from structured data.

---

## Scope

This module **only understands the HTTP protocol**. It does not read from sockets, it does not access the filesystem, it does not consult the configuration. Its sole responsibility is to transform raw bytes into structured request objects, and structured response data into valid HTTP response text.

## Expected Input

A raw HTTP request looks like this:

```
GET /index.html HTTP/1.1\r\n
Host: localhost:8080\r\n
User-Agent: curl/7.68.0\r\n
Accept: */*\r\n
\r\n
```

A POST request with a body:

```
POST /upload HTTP/1.1\r\n
Host: localhost:8080\r\n
Content-Type: application/x-www-form-urlencoded\r\n
Content-Length: 27\r\n
\r\n
field1=value1&field2=value2
```

The structure is always: **request line**, then **headers**, then **empty line** (`\r\n\r\n`), then optionally a **body**.

## What to Parse (Request)

| Component | Description |
|-----------|-------------|
| Method | `GET`, `POST`, `DELETE` (minimum). Must accept any string without crashing |
| URI | The path requested (e.g., `/index.html`, `/upload/photo.png`) |
| Query string | Everything after `?` in the URI (e.g., `/search?q=test`) — separate it from the path |
| HTTP version | `HTTP/1.0` or `HTTP/1.1` |
| Headers | Key-value pairs. Keys are case-insensitive per the RFC |
| Body | Present only when `Content-Length` or `Transfer-Encoding: chunked` indicates it |

### Chunked Transfer Encoding

When `Transfer-Encoding: chunked` is present, the body arrives in chunks:

```
4\r\n
Wiki\r\n
7\r\n
pedia i\r\n
0\r\n
\r\n
```

Each chunk has: **size in hex**, `\r\n`, **data**, `\r\n`. A chunk of size `0` marks the end. The module must reassemble these chunks into a single body. Why? Because the rest of the server (and CGI) expects a complete body — the subject explicitly says the server must un-chunk before passing to CGI.

## What to Build (Response)

A valid HTTP response:

```
HTTP/1.1 200 OK\r\n
Content-Type: text/html\r\n
Content-Length: 13\r\n
\r\n
Hello, world!
```

The module must construct this from structured data: status code, reason phrase, headers, and body.

### Status Codes to Support (Minimum)

| Code | Reason | When |
|------|--------|------|
| 200 | OK | Successful GET, POST |
| 201 | Created | Successful file upload |
| 204 | No Content | Successful DELETE |
| 301 | Moved Permanently | Redirect (from config) |
| 302 | Found | Temporary redirect |
| 400 | Bad Request | Malformed request |
| 403 | Forbidden | Permission denied |
| 404 | Not Found | Resource doesn't exist |
| 405 | Method Not Allowed | Method not in location's allowed list |
| 413 | Payload Too Large | Body exceeds `client_max_body_size` |
| 500 | Internal Server Error | Server-side failure (e.g., CGI crash) |
| 501 | Not Implemented | Unknown or unsupported method |
| 505 | HTTP Version Not Supported | Not HTTP/1.0 or HTTP/1.1 |

> This is the minimum set derived from the subject and evaluation. The full list of HTTP status codes is public — during evaluation they will check that you use the correct ones.

## Interface with the Rest of the Server

The Sockets module reads raw bytes and passes them to this module for parsing. This module returns a structured request object. The server core then consults Config to decide *what to do* with that request, and uses this module again to build the response.

The flow is: **Sockets** → raw bytes → **HTTP parser** → structured request → **server logic** (uses Config) → structured response → **HTTP response builder** → raw bytes → **Sockets**

The concrete structures (`HttpRequest`, `HttpResponse`, or whatever you call them) will be defined together when both modules are more advanced. For now, think that a request has: method, URI, path, query string, version, a map of headers, and a body (as a string or byte buffer). A response has: version, status code, reason, a map of headers, and a body.

## Validation

The parser must handle at least:

- Incomplete request line (missing method, URI, or version).
- Invalid HTTP version (anything other than `HTTP/1.0` or `HTTP/1.1`).
- Missing `Host` header in HTTP/1.1 requests (it's mandatory per RFC 2616).
- `Content-Length` with a non-numeric or negative value.
- Mismatch between declared `Content-Length` and actual body size.
- Headers without `:` separator.
- Unknown methods must **not** crash — return 501, not a segfault.

> The parser should be lenient about what it accepts (handle messy clients) but strict about what it produces (valid responses).

## Quick Reference

- `\r\n` (CRLF) is the line ending in HTTP — not just `\n`.
- Headers end at the first empty line (`\r\n\r\n`). Everything after that is body.
- Header names are case-insensitive: `Content-Length`, `content-length`, and `CONTENT-LENGTH` are all the same.
- The URI might need percent-decoding (`%20` → space), but keep it simple at first.

## Documentation

- [RFC 2616 — HTTP/1.1](https://www.rfc-editor.org/rfc/rfc2616) (the classic reference)
- [RFC 7230 — Message Syntax and Routing](https://www.rfc-editor.org/rfc/rfc7230) (updated, clearer on parsing)
- [HTTP Made Really Easy](https://www.jmarshall.com/easy/http/) (practical tutorial)
- [MDN — HTTP Messages](https://developer.mozilla.org/en-US/docs/Web/HTTP/Guides/Messages)
