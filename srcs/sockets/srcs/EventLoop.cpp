#include "EventLoop.hpp"

#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <vector>

EventLoop::EventLoop(std::vector<Server *> servers)
    : _servers(servers), _nfds(0), _epoll_fd(-1), _exhaustion_fd(-1) {}

EventLoop::~EventLoop() {
    std::set<Connection *>                deleted_conns;
    std::map<int, Connection *>::iterator it = _connections.begin();

    for (; it != _connections.end(); ++it) {
        if (deleted_conns.find(it->second) == deleted_conns.end()) {
            it->second->forceKillCgi();
            deleted_conns.insert(it->second);
            delete it->second;
        }
    }
    _connections.clear();

    while (::waitpid(-1, NULL, 0) > 0);

    if (_exhaustion_fd != -1) ::close(_exhaustion_fd);

    if (_epoll_fd != -1) ::close(_epoll_fd);

    for (size_t i = 0; i < _listeners.size(); i++) {
        delete _listeners[i];
    }
    _listeners.clear();
}

bool EventLoop::epollAdd(int fd, uint32_t events) {
    struct epoll_event ev;

    ::memset(&ev, 0, sizeof(ev));
    ev.events  = events;
    ev.data.fd = fd;
    return (::epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, fd, &ev) == 0);
}

bool EventLoop::epollMod(int fd, uint32_t events) {
    struct epoll_event ev;

    ::memset(&ev, 0, sizeof(ev));
    ev.events  = events;
    ev.data.fd = fd;
    return (::epoll_ctl(_epoll_fd, EPOLL_CTL_MOD, fd, &ev) == 0);
}

void EventLoop::createEpoll() {
    _epoll_fd = ::epoll_create(EPOLL_SIZE);

    if (_epoll_fd < 0) {
        throw std::runtime_error(std::string("epoll_create() error: ") +
                                 ::strerror(errno));
    }
}

void EventLoop::reserveExhaustionFd() {
    _exhaustion_fd = ::open("/dev/null", O_RDONLY);
    if (_exhaustion_fd < 0) {
        ::close(_epoll_fd);
        throw std::runtime_error(
            "Failed to open /dev/null for emergency exhaustion descriptor "
            "reservation");
    }
}

void EventLoop::setupListeners() {
    for (size_t i = 0; i < _servers.size(); i++) {
        Server *config = _servers[i];

        std::stringstream ss;
        ss << config->getListen();

        bool already_listening = false;
        int  existing_fd       = -1;
        for (size_t j = 0; j < _listeners.size(); ++j) {
            if (_listeners[j]->getHost() == config->getHost() &&
                _listeners[j]->getPort() == ss.str()) {
                already_listening = true;
                existing_fd       = _listeners[j]->getServerSocket();
                break;
            }
        }

        if (already_listening) {
            const std::vector<std::string> &new_names = config->getNames();
            std::vector<Server *> &old_servers = _server_sockets[existing_fd];

            for (size_t k = 0; k < old_servers.size(); ++k) {
                const std::vector<std::string> &old_names =
                    old_servers[k]->getNames();

                // Reject if both blocks have no server_name (duplicate default
                // servers)
                if (new_names.empty() && old_names.empty()) {
                    throw std::runtime_error(
                        "Duplicate default server on the same port");
                }

                // Reject if any server_name in the new block already exists in
                // the old block
                for (size_t n = 0; n < new_names.size(); ++n) {
                    if (std::find(old_names.begin(), old_names.end(),
                                  new_names[n]) != old_names.end()) {
                        throw std::runtime_error(
                            "Duplicate server_name on the same port");
                    }
                }
            }
            old_servers.push_back(config);
            continue;
        }

        ListenSocket *listener = new ListenSocket(config->getHost(), ss.str());

        if (listener->setup()) {
            int fd = listener->getServerSocket();
            _listeners.push_back(listener);

            _server_sockets[fd].push_back(config);

            if (epollAdd(fd, EPOLLIN) == false) {
                throw std::runtime_error(std::string("epoll_ctl error: ") +
                                         ::strerror(errno));
            }
        } else {
            delete listener;
            throw std::runtime_error(
                "Server setup error: failed to bind and listen on " +
                config->getHost() + ":" + ss.str());
        }
    }

    if (_listeners.empty() == true) {
        throw std::runtime_error("No listeners.");
    }
}

void EventLoop::init() {
    createEpoll();
    reserveExhaustionFd();
    setupListeners();
}

void EventLoop::waitConnections() {
    _nfds = ::epoll_wait(_epoll_fd, _events, MAX_EVENTS, EPOLL_TIMEOUT_MS);
    if (_nfds == -1 && g_running == true) {
        std::cerr << "epoll wait error." << std::endl;
    }
}

bool EventLoop::processClientEvent(Connection *conn, int current_fd,
                                   uint32_t events) {
    if ((events & EPOLLERR) || (events & EPOLLHUP)) {
        if (current_fd == conn->getCgiWriteFd()) {
            conn->handleCgiError();
            registerResponseReady(conn);
            return true;
        }
    }

    if ((events & EPOLLIN) || (events & EPOLLHUP) || (events & EPOLLERR)) {
        if (conn->handleRead(current_fd) == false) {
            connectionToClose(*conn);
            return false;
        }
    } else if (events & EPOLLOUT) {
        if (conn->handleWrite(current_fd) == false) {
            connectionToClose(*conn);
            return false;
        }
    }

    if (!conn->isResponseReady() && conn->getWriteOffset() == 0 &&
        current_fd == conn->getFd()) {
        epollMod(current_fd, EPOLLIN);
    }
    return true;
}

void EventLoop::registerCgiFds(Connection *conn) {
    int read_fd  = conn->getCgiReadFd();
    int write_fd = conn->getCgiWriteFd();

    _connections[read_fd]  = conn;
    _connections[write_fd] = conn;

    epollAdd(read_fd, EPOLLIN);
    epollAdd(write_fd, EPOLLOUT);

    conn->clearNewCgiFds();
}

void EventLoop::registerResponseReady(Connection *conn) {
    uint32_t events = EPOLLOUT;
    if (conn->getReadClosed() == false) {
        events |= EPOLLIN;
    }
    epollMod(conn->getFd(), events);
}

void EventLoop::run() {
    _nfds     = -1;
    g_running = true;

    init();
    while (g_running) {
        waitConnections();
        dispatchEvents();
        expireConnections();
        sweepZombies();
    }
}

void EventLoop::dispatchEvents() {
    _unregistered_fds.clear();

    for (int n = 0; n < _nfds; ++n) {
        int fd = _events[n].data.fd;

        if (_to_close.count(fd) || _unregistered_fds.count(fd)) {
            continue;
        }
        try {
            dispatchEvent(fd, _events[n].events);
        } catch (const std::exception &e) {
            std::cerr << "webserv: recovered, dropping fd " << fd << ": "
                      << e.what() << std::endl;
            dropConnection(fd);
        } catch (...) {
            std::cerr << "webserv: recovered, dropping fd " << fd << std::endl;
            dropConnection(fd);
        }
    }
}

void EventLoop::dispatchEvent(int fd, uint32_t events) {
    if (_server_sockets.count(fd)) {
        handleNewConnection(fd);
        return;
    }

    std::map<int, Connection *>::iterator it = _connections.find(fd);
    if (it == _connections.end()) {
        std::cerr << "missing epoll event fd " << fd << std::endl;
        return;
    }

    Connection *conn = it->second;
    if (processClientEvent(conn, fd, events) == true) {
        if (conn->hasNewCgiFds() == true) {
            registerCgiFds(conn);
        }
        if (conn->isResponseReady() == true) {
            registerResponseReady(conn);
        }
    }
}

void EventLoop::expireConnections() {
    try {
        checkTimeOuts();
        closeConnection();
    } catch (const std::exception &e) {
        std::cerr << "webserv: recovered in cleanup: " << e.what() << std::endl;
    }
}

void EventLoop::handleNewConnection(int server_fd) {
    ListenSocket *listener = NULL;
    for (size_t i = 0; i < _listeners.size(); ++i) {
        if (_listeners[i]->getServerSocket() == server_fd) {
            listener = _listeners[i];
            break;
        }
    }

    if (!listener) return;

    const std::vector<Server *> &current_servers = _server_sockets[server_fd];

    struct sockaddr_in peer_address;
    int                client_fd = listener->createClientSocket(peer_address);
    if (client_fd == -1) {
        if (_exhaustion_fd != -1) {
            ::close(_exhaustion_fd);
            _exhaustion_fd = -1;
            listener->dropPendingConnection();
            _exhaustion_fd = ::open("/dev/null", O_RDONLY);
        }
        return;
    }

    Connection *new_connection =
        new Connection(client_fd, peer_address, &current_servers, this);

    if (epollAdd(client_fd, EPOLLIN) == false) {
        std::cerr << "epoll_ctl client error: " << ::strerror(errno)
                  << std::endl;
        delete new_connection;
        return;
    }
    _connections[client_fd] = new_connection;
}

void EventLoop::connectionToClose(Connection &conn) {
    _to_close.insert(conn.getFd());
}

void EventLoop::dropConnection(int fd) {
    std::map<int, Connection *>::iterator it = _connections.find(fd);
    if (it == _connections.end()) return;
    try {
        connectionToClose(*it->second);
    } catch (...) {
    }
}

void EventLoop::closeConnection() {
    std::set<int>::iterator init = _to_close.begin();
    std::set<int>::iterator end  = _to_close.end();

    for (; init != end; init++) {
        int                                   fd      = *init;
        std::map<int, Connection *>::iterator conn_it = _connections.find(fd);
        if (conn_it == _connections.end()) {
            continue;
        }
        Connection *current_conn = conn_it->second;
        current_conn->forceKillCgi();

        std::vector<int> const &registered = current_conn->getRegisteredFds();
        for (size_t i = 0; i < registered.size(); i++) {
            int target_fd = registered.at(i);

            if (target_fd != -1 &&
                _connections.find(target_fd) != _connections.end() &&
                _connections[target_fd] == current_conn) {
                ::epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, target_fd, NULL);
                _connections.erase(target_fd);
            }
        }
        delete current_conn;
    }
    _to_close.clear();
}

void EventLoop::checkTimeOuts() {
    time_t                    new_time = time(NULL);
    std::vector<Connection *> timed_out_cgi;
    std::vector<Connection *> timed_out_idle;

    std::map<int, Connection *>::iterator i = _connections.begin();
    for (; i != _connections.end(); i++) {
        if (_to_close.count(i->first)) continue;
        if (i->first == i->second->getFd()) {
            if (i->second->isCgiActive() == true &&
                i->second->isCgiTimedOut(new_time) == true) {
                timed_out_cgi.push_back(i->second);
            } else if (i->second->isIdleTimedOut(new_time) == true) {
                timed_out_idle.push_back(i->second);
            }
        }
    }

    for (size_t j = 0; j < timed_out_cgi.size(); ++j) {
        timed_out_cgi[j]->handleCgiTimedOut();
        registerResponseReady(timed_out_cgi[j]);
    }

    for (size_t j = 0; j < timed_out_idle.size(); ++j) {
        Connection *conn = timed_out_idle[j];
        if (conn->isRequestStarted() && !conn->isRequestCompleted()) {
            conn->handleIdleTimedOut();
            registerResponseReady(conn);
        } else {
            connectionToClose(*conn);
        }
    }
}

void EventLoop::collectOpenFds(std::vector<int> &out) const {
    out.clear();
    if (_epoll_fd != -1) out.push_back(_epoll_fd);
    if (_exhaustion_fd != -1) out.push_back(_exhaustion_fd);
    for (size_t i = 0; i < _listeners.size(); i++) {
        out.push_back(_listeners[i]->getServerSocket());
    }
    std::map<int, Connection *>::const_iterator it = _connections.begin();
    for (; it != _connections.end(); it++) {
        out.push_back(it->first);
    }
}

void EventLoop::unregisterFd(int fd) {
    if (fd == -1) return;
    if (_connections.count(fd)) {
        ::epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, fd, NULL);
        _connections.erase(fd);
        _unregistered_fds.insert(fd);
    }
}

void EventLoop::sweepZombies() {
    while (::waitpid(-1, NULL, WNOHANG) > 0);
}
