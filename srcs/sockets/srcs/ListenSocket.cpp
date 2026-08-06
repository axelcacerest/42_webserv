#include "ListenSocket.hpp"

bool ListenSocket::setup(void) {
    _getaddrinfo();
    for (_current_rp = _address_info; _current_rp != NULL;
         _current_rp = _current_rp->ai_next) {
        _socket();
        if (_listen_fd == -1) continue;

        _setsockopt();
        _setNonBlocking();
        _bind();
        if (_listen_fd == -1) continue;

        _listen();
        if (_listen_fd != -1) break;
    }

    if (_address_info) {
        ::freeaddrinfo(_address_info);
        _address_info = NULL;
    }

    if (_listen_fd == -1) {
        std::cerr << "Server setup error (Failed to bind and listen): "
                  << ::strerror(errno) << std::endl;
        return false;
    }
    return true;
}

void ListenSocket::_getaddrinfo(void) {
    struct addrinfo hints;
    int             s;

    ::memset(&hints, 0, sizeof(struct addrinfo));
    hints.ai_family   = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = 0;
    hints.ai_flags    = 0;

    s = ::getaddrinfo(_host.c_str(), _port.c_str(), &hints, &_address_info);
    if (s != 0) {
        std::cerr << "getaddrinfo Error: " << ::gai_strerror(s) << std::endl;
        _address_info = NULL;
    }
}

void ListenSocket::_socket(void) {
    _listen_fd = ::socket(_current_rp->ai_family, _current_rp->ai_socktype,
                          _current_rp->ai_protocol);
}

void ListenSocket::_setsockopt(void) {
    int optval = 1;
    if (::setsockopt(_listen_fd, SOL_SOCKET, SO_REUSEADDR, &optval,
                     sizeof(int)) < 0) {
        std::cerr << "setsockopt: SO_REUSEADDR failed" << std::endl;
        ::close(_listen_fd);
        _listen_fd = -1;
    }
}

void ListenSocket::_setNonBlocking(void) {
    if (_listen_fd == -1) return;
    if (set_fcntl(_listen_fd) == false) {
        std::cerr << "fcntl error: " << ::strerror(errno) << std::endl;
        ::close(_listen_fd);
        _listen_fd = -1;
    }
}

void ListenSocket::_bind(void) {
    if (_listen_fd == -1) return;
    if (::bind(_listen_fd, _current_rp->ai_addr, _current_rp->ai_addrlen) < 0) {
        std::cerr << "bind() error: " << ::strerror(errno) << std::endl;
        ::close(_listen_fd);
        _listen_fd = -1;
    }
}

void ListenSocket::_listen(void) {
    if (_listen_fd == -1) return;
    if (::listen(_listen_fd, BACKLOG) < 0) {
        std::cerr << "listen() error: " << ::strerror(errno) << std::endl;
        ::close(_listen_fd);
        _listen_fd = -1;
    }
}

ListenSocket::ListenSocket()
    : _host(SERVER_ADDRESS),
      _port(SERVER_PORT),
      _address_info(NULL),
      _current_rp(NULL),
      _listen_fd(-1) {}

ListenSocket::ListenSocket(std::string const &host, std::string const &port)
    : _host(host),
      _port(port),
      _address_info(NULL),
      _current_rp(NULL),
      _listen_fd(-1) {}

ListenSocket::~ListenSocket() {
    if (_listen_fd != -1) {
        ::close(_listen_fd);
    }
}

int ListenSocket::getServerSocket(void) const {
    return (_listen_fd);
}

std::string ListenSocket::getHost() const {
    return (_host);
}
std::string ListenSocket::getPort() const {
    return (_port);
}

int ListenSocket::createClientSocket(struct sockaddr_in &peer_address) const {
    socklen_t peer_address_length = sizeof(peer_address);
    int       client_socket =
        ::accept(_listen_fd, reinterpret_cast<struct sockaddr *>(&peer_address),
                 &peer_address_length);

    if (client_socket == -1) {
        return (-1);
    }

    if (set_fcntl(client_socket) == false) {
        std::cerr << "client fcntl error: " << ::strerror(errno) << std::endl;
        ::close(client_socket);
        return (-1);
    }
    return (client_socket);
}

void ListenSocket::dropPendingConnection() const {
    struct sockaddr_in peer_address;
    socklen_t          peer_address_length = sizeof(peer_address);
    int                client_socket =
        ::accept(_listen_fd, reinterpret_cast<struct sockaddr *>(&peer_address),
                 &peer_address_length);

    if (client_socket != -1) {
        ::close(client_socket);
    }
}
