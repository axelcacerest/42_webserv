#include "EventLoop.hpp"

EventLoop::EventLoop() : _epoll_fd(-1), running(false) {}

EventLoop::~EventLoop() {
    ::close(_epoll_fd);
    ::close(_server_socket);
}

void EventLoop::handleNewServer() {
    _ev.events = EPOLLIN;
    _ev.data.fd = _server_socket;

    if (::epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, _server_socket, &_ev) < 0) {
        std::cout << "epoll_ctl error: " << ::strerror(errno) << std::endl;
        exit(EXIT_FAILURE);
    }
}

void EventLoop::init() {
    _server.setup();
    _server_socket = _server.getServerSocket();
    _client = -1;

    _epoll_fd = ::epoll_create(10);

    if (_epoll_fd < 0) {
        std::cout << "epoll_create() error: " << ::strerror(errno) << std::endl;
        exit(EXIT_FAILURE);
    }

    handleNewServer();
}

void EventLoop::waitConnections() {
    _nfds = ::epoll_wait(_epoll_fd, _events, MAX_EVENTS, -1);
    if (_nfds == -1) {
        std::cout << "epoll wait error: " << ::strerror(errno) << std::endl;
    }
}

void EventLoop::run() {
    int current_fd;
    struct epoll_event current_event;
    _nfds = -1;

    init();
    while (g_running) {
        waitConnections();
        for (int n = 0; n < _nfds; ++n) {
            current_event = _events[n];
            current_fd = current_event.data.fd;
            if (current_fd == _server_socket) {
                handleNewConnection();
            } else {
                Connection *conn = _connections[current_fd];
                if ((current_event.events & EPOLLIN) ||
                    (current_event.events & EPOLLHUP)) {
                    if (conn->handleRead(current_fd) == false) {
                        connectionToClose(*conn);
                        continue;
                    }
                } else if (current_event.events & EPOLLOUT) {
                    if (conn->handleWrite(current_fd) == false) {
                        connectionToClose(*conn);
                        continue;
                    }
                }

                if (conn->hasNewCgiFds()) {
                    int read_fd = conn->getCgiReadFd();
                    int write_fd = conn->getCgiWriteFd();

                    _connections[read_fd] = conn;
                    _connections[write_fd] = conn;

                    _ev.events = EPOLLIN;
                    _ev.data.fd = read_fd;
                    ::epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, read_fd, &_ev);

                    _ev.events = EPOLLOUT;
                    _ev.data.fd = write_fd;
                    ::epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, write_fd, &_ev);

                    conn->clearNewCgiFds();
                }

                if (conn->isResponseReady()) {
                    _ev.events = EPOLLOUT;
                    _ev.data.fd = conn->getFd();
                    ::epoll_ctl(_epoll_fd, EPOLL_CTL_MOD, conn->getFd(), &_ev);
                }
            }
        }
        closeConnection();
    }
}

void EventLoop::handleNewConnection() {
    _client = _server.createClientSocket();
    if (_client == -1)
        return;

    Connection *new_connection = new Connection(_client);

    _ev.events = EPOLLIN;
    _ev.data.fd = _client;
    if (::epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, _client, &_ev) == -1) {
        std::cout << "epoll_ctl client error: " << ::strerror(errno)
                  << std::endl;
        delete new_connection;
        ::close(_client);
        return;
    }
    _connections[_client] = new_connection;
}

void EventLoop::connectionToClose(Connection &conn) {
    _to_close.insert(conn.getFd());
}

void EventLoop::closeConnection() {
    std::set<int>::iterator init = _to_close.begin();
    std::set<int>::iterator end = _to_close.end();

    for (; init != end; init++) {
        int fd = *init;
        ::epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, fd, NULL);
        ::close(fd);
        delete _connections[fd];

        _connections.erase(fd);
    }

    _to_close.clear();
}
