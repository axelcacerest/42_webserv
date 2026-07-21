#ifndef MACROS_HPP
#define MACROS_HPP

#ifndef SERVER_ADDRESS
#define SERVER_ADDRESS "127.0.0.1"
#endif

#ifndef SERVER_PORT
#define SERVER_PORT "3001"
#endif

#ifndef BACKLOG
#define BACKLOG 16
#endif

#ifndef MAX_EVENTS
#define MAX_EVENTS 1024
#endif

#ifndef EPOLL_TIMEOUT_MS
#define EPOLL_TIMEOUT_MS 1000
#endif

#ifndef RECV_CHUNK
#define RECV_CHUNK 8192
#endif

#ifndef SEND_CHUNK
#define SEND_CHUNK 8192
#endif

#ifndef CGI_PYTHON_PATH
#define CGI_PYTHON_PATH "/usr/bin/python3"
#endif

#ifndef CGI_CHUNK_SIZE
#define CGI_CHUNK_SIZE 1024
#endif

#ifndef CGI_TIMEOUT_S
#define CGI_TIMEOUT_S 5
#endif

#ifndef IDLE_TIMEOUT_S
#define IDLE_TIMEOUT_S 300
#endif

#ifndef STATUS_CODE_SERVER_TIMEOUT
#define STATUS_CODE_SERVER_TIMEOUT 504
#endif

#ifndef CGI_MAX_OUTPUT
#define CGI_MAX_OUTPUT 10485760 // 10 megabytes
#endif

#ifndef EPOLL_SIZE
#define EPOLL_SIZE 10
#endif

#ifndef STATUS_CODE_OK
#define STATUS_CODE_OK 200
#endif

#ifndef STATUS_CODE_REQUEST_TIMEOUT
#define STATUS_CODE_REQUEST_TIMEOUT 408
#endif

#ifndef STATUS_CODE_INTERNAL_SERVER_ERROR
#define STATUS_CODE_INTERNAL_SERVER_ERROR 500
#endif

#ifndef STATUS_CODE_BAD_GATEWAY
#define STATUS_CODE_BAD_GATEWAY 502
#endif

#ifndef HTTP_VERSION
#define HTTP_VERSION "HTTP/1.1"
#endif

#ifndef SERVER_SOFTWARE_VERSION
#define SERVER_SOFTWARE_VERSION "webserv/1.0"
#endif

#ifndef CGI_VERSION
#define CGI_VERSION "CGI/1.1"
#endif

#ifndef CGI_REDIRECT_STATUS
#define CGI_REDIRECT_STATUS "200"
#endif

#ifndef MAX_HEADER_SIZE
#define MAX_HEADER_SIZE 8192
#endif

#ifndef DEFAULT_MAX_BODY_SIZE
#define DEFAULT_MAX_BODY_SIZE 1048576
#endif

#endif
