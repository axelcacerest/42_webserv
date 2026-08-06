#ifndef MACROS_HPP
#define MACROS_HPP

#ifndef SERVER_ADDRESS
#define SERVER_ADDRESS "127.0.0.1"
#endif

#ifndef SERVER_PORT
#define SERVER_PORT "3001"
#endif

#ifndef BACKLOG
#define BACKLOG 1024
#endif

#ifndef MAX_EVENTS
#define MAX_EVENTS 1024
#endif

#ifndef EPOLL_TIMEOUT_MS
#define EPOLL_TIMEOUT_MS 100 /* 0.1 s */
#endif

#ifndef RECV_CHUNK
#define RECV_CHUNK 131072 /* 128 KB */
#endif

#ifndef CGI_CHUNK_SIZE
#define CGI_CHUNK_SIZE 65536 /* 64 KB */
#endif

#ifndef CGI_TIMEOUT_S
#define CGI_TIMEOUT_S 5 /* 5 s */
#endif

#ifndef IDLE_TIMEOUT_S
#define IDLE_TIMEOUT_S 65 /* 65 s */
#endif

#ifndef EPOLL_SIZE
#define EPOLL_SIZE 10
#endif

#ifndef HTTP_VERSION
#define HTTP_VERSION "HTTP/1.1"
#endif

#ifndef SERVER_SOFTWARE_VERSION
#define SERVER_SOFTWARE_VERSION "webserv/1.0"
#endif

#ifndef MAX_CGI_OUTPUT
#define MAX_CGI_OUTPUT 125829120 /* 120 MB */
#endif

#ifndef CGI_VERSION
#define CGI_VERSION "CGI/1.1"
#endif

#ifndef CGI_REDIRECT_STATUS
#define CGI_REDIRECT_STATUS "200"
#endif

#ifndef MAX_HEADER_SIZE
#define MAX_HEADER_SIZE 8192 /* 8 KB */
#endif

#ifndef DEFAULT_MAX_BODY_SIZE
#define DEFAULT_MAX_BODY_SIZE 1048576 /* 1024 KB */
#endif

#ifndef DEFAULT_HOST
#define DEFAULT_HOST "0.0.0.0"
#endif

#ifndef MAX_SESSIONS
#define MAX_SESSIONS 10000
#endif

#ifndef SESSION_CLEANUP_INTERVAL_S
#define SESSION_CLEANUP_INTERVAL_S 60 /* 60 s */
#endif

#ifndef SESSION_TTL_S
#define SESSION_TTL_S 300
#endif

#ifndef SPILL_THRESHOLD
#define SPILL_THRESHOLD 1048576
#endif

#endif
