*This project has been created as part of the 42 curriculum by acaceres, adrlinei, alcacere.*

# Webserv

## Description
Webserv is a lightweight web server written from scratch in C++98, without any
external library. It answers HTTP/1.1 requests — serving static files, accepting
uploads and running CGI scripts — for any standard web browser, and stays
available under heavy load.

Like NGINX, it is driven entirely by a configuration file: `server` blocks declare
the interface:port pairs to listen on, and per-route rules define allowed methods,
redirections, directory listing and CGI handling. All client I/O goes through a
single non-blocking event loop, so a slow request never blocks the others.

## Features

- GET / POST / DELETE / HEAD
- Static file serving, directory listing (autoindex), index files
- File uploads
- HTTP redirections, per-route method restrictions
- Custom + default error pages
- Client body size limit
- CGI (python3, bash, nodejs)
- Multiple ports / multiple server blocks
- Bonus: cookies & sessions, multiple CGI types

## Instructions

### Requirements

- A C++98-capable compiler (`c++`) and `make`
- Linux (the event loop uses `epoll`)
- `python3` and `bash` for the CGI scripts shipped in `www/cgi-bin`

### Build

```bash
make          # build ./webserv
make clean    # remove object files
make fclean   # remove objects and binary
make re       # rebuild from scratch
```

### Run

```bash
./webserv [configuration file]   # falls back to conf/default.conf when no argument is given
```

### Quick test

```bash
curl -i http://localhost:8080/                                            # static file
```

Or just open `http://localhost:8080/` in a browser. Other ready-to-use setups
live in `conf/`.

## Configuration file

NGINX-like syntax. One `server` block per interface:port, one `location` block per route:

```nginx
server {
    listen localhost:8080;                        # interface:port, or just a port
    error_page 404 ./www/errors/404.html;
    client_max_body_size 1M;            # max request body size

    location / {
        root ./www/static-files/;       # directory the route is served from
        index index.html;               # file served when the target is a directory
        methods GET;                    # accepted HTTP methods
        autoindex on;                   # directory listing
    }

    location /upload {
        root ./www/upload;
        methods GET POST DELETE;
        upload_dir ./www/upload;        # where uploaded files are stored
    }
}
```

Also available: `server_name`, `idle_timeout`, `cgi_timeout`, `return` for
redirections, `cgi_extensions` / `cgi_paths` to enable CGI on a route, and
`session on` for cookie-based sessions. See `conf/` for complete examples.

## Technical choices

The design follows the core requirements of the subject:

- **A single event loop** (`epoll`) drives every socket, listeners included. Nothing
  is read or written without the loop reporting the descriptor as ready, and `errno`
  is never inspected to decide what to do after a read or a write.
- **Fully non-blocking**: all sockets and pipes are non-blocking, so a slow or dead
  client can never stall the server, and no request hangs indefinitely.
- **`fork()` is used for CGI only**; CGI processes talk to the server through pipes
  registered in the same loop, and are killed on timeout.

## Resources
- [RFC 1945: Hypertext Transfer Protocol -- HTTP/1.0](https://www.rfc-editor.org/info/rfc1945/)
- [RFC 9112 HTTP/1.1](https://www.rfc-editor.org/rfc/rfc9112.html)
- [RFC 3875: The Common Gateway Interface (CGI) Version 1.1](https://www.rfc-editor.org/info/rfc3875/)
- [Taking complete control: why IO multiplexing works well for webservers and GUIs.](https://youtu.be/oD94jnuOHLM?si=YTaT35eFU6b2hVLa)

### Use of AI

AI was used as a support tool, never as a replacement for our own work:

- **Documentation**: drafting this README and the notes in the source tree.
- **Debugging**: getting a second opinion when tracking down bugs.
- **Testing**: helping build the test cases and configuration files used to
  exercise the server.

Every suggestion was reviewed, tested and understood by us before being kept.