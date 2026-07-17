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

#endif
