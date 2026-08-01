# Config Module

Configuration file parser. Reads a file with NGINX-inspired syntax and converts it into data structures that the rest of the server consults.

---

## Scope

This module **only parses and validates**. It does not open sockets, it doesn't touch HTTP, it doesn't serve files. Its sole responsibility is to transform plain text into structured data and detect configuration errors before the server starts.

## Expected Format

The configuration is organized into `server` blocks that contain `location` blocks. Minimal example:

```nginx
server {
    listen 8080;
    server_name localhost;
    error_page 404 /errors/404.html;
    client_max_body_size 1M;

    location / {
        root /var/www/html;
        index index.html;
        methods GET;
        autoindex off;
    }

    location /upload {
        root /var/www/uploads;
        methods GET POST DELETE;
        upload_dir /var/www/uploads/files;
    }

    location /cgi-bin {
        root /var/www/cgi;
        methods GET POST;
        cgi_extensions .py;
        cgi_paths /usr/bin/python3;
    }

    location /old-page {
        redirect 301 /new-page;
    }
}
```

There can be **multiple `server` blocks**, each listening on a different `host:port` (or the same port with a different `server_name` if virtual hosts are implemented).

## Directives to Support

| Directive | Context | Description |
|-----------|----------|-------------|
| `listen` | server | `port` or `host:port` |
| `server_name` | server | Server name (optional) |
| `error_page` | server | Code + path to error file |
| `client_max_body_size` | server | Maximum body size (e.g., `1M`, `4096`) |
| `root` | location | Root directory for resolving URIs |
| `index` | location | Default file when a directory is requested |
| `methods` | location | Allowed HTTP methods (e.g., `GET POST`) |
| `autoindex` | location | `on` / `off` — directory listing |
| `redirect` | location | Code + destination URL |
| `upload_dir` | location | Directory where uploaded files are saved |
| `cgi_extensions` | location | One or more extensions (matched by position with `cgi_paths`) |
| `cgi_paths` | location | One or more interpreter paths (matched by position with `cgi_extensions`) |

> These are the minimum directives covered by the subject. If you find you need any more, mention it before implementing it.

## Interface with the Rest of the Server

The module must expose a function or constructor that receives the path to the configuration file and returns the parsed data. The server will use these structures to:

- Know which ports to listen on and create sockets (sockets module).
- Decide how to respond to each request based on the matching `location`.
- Look up error pages, body limits, CGI configuration, etc.

The concrete structures (`ServerConfig`, `LocationConfig`, or whatever you call them) will be defined together when both modules are more advanced. For now, design thinking that each `server` has an "array" of `location` and each `location` has its fields.

## Validation

The parser must reject with a clear error message at least:

- Invalid syntax (unclosed braces, directives without values).
- Duplicate `listen` with the same `host:port` in different servers (without virtual hosts).
- Paths for `root` or `error_page` that do not exist on disk.
- `client_max_body_size` with a non-numeric or negative value.
- `location` without a defined `root` (unless it's a pure redirect).

## Quick Reference

- Look at how `nginx.conf` is structured (only the `server {}` and `location {}` part).
- No regex is required in `location` paths, prefix matching is enough.

## Documentation
- [Nginx Beginner’s Guide](https://nginx.org/en/docs/beginners_guide.html)
- [How nginx processes a request](https://nginx.org/en/docs/http/request_processing.html)