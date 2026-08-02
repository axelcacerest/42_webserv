#include "EventLoop.hpp"
#include <stdexcept>
#include <sys/epoll.h>
#include <sstream>
#include <cstring>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>

EventLoop::EventLoop(std::vector<Server*> servers)
    : _servers(servers),
      _nfds(0),
      _epoll_fd(-1),
      _exhaustion_fd(-1) {}

EventLoop::~EventLoop() {
	std::set<Connection*> deleted_conns;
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
    
    if (_exhaustion_fd != -1)
        ::close(_exhaustion_fd);
    
    if (_epoll_fd != -1)
        ::close(_epoll_fd);
        
    for (size_t i = 0; i < _listeners.size(); i++) {
        delete _listeners[i];
    }
    _listeners.clear();
}

// Every epoll registration in this class goes through these two helpers, so the
// event mask asked for is always visible at the call site.
bool EventLoop::epollAdd(int fd, uint32_t events) {
    struct epoll_event ev;

    ::memset(&ev, 0, sizeof(ev));
    ev.events = events;
    ev.data.fd = fd;
    return (::epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, fd, &ev) == 0);
}

bool EventLoop::epollMod(int fd, uint32_t events) {
    struct epoll_event ev;

    ::memset(&ev, 0, sizeof(ev));
    ev.events = events;
    ev.data.fd = fd;
    return (::epoll_ctl(_epoll_fd, EPOLL_CTL_MOD, fd, &ev) == 0);
}

// Creates the single epoll instance every socket of the server multiplexes on.
// On failure the descriptors already opened are left to the destructor.
void EventLoop::createEpoll() {
    _epoll_fd = ::epoll_create(EPOLL_SIZE);
    if (_epoll_fd < 0) {
        throw std::runtime_error(std::string("epoll_create() error: ") + ::strerror(errno));
    }
    if (::fcntl(_epoll_fd, F_SETFD, FD_CLOEXEC) < 0) {
        throw std::runtime_error(std::string("fcntl(_epoll_fd, FD_CLOEXEC) error: ") + ::strerror(errno));
    }
}

// Holds one descriptor in reserve. When accept() fails because the process hit
// its descriptor limit, this one is released so the pending connection can be
// accepted and immediately dropped; otherwise the unaccepted client would keep
// the listening socket readable and spin the loop forever.
void EventLoop::reserveExhaustionFd() {
    _exhaustion_fd = ::open("/dev/null", O_RDONLY);
    if (_exhaustion_fd < 0) {
        throw std::runtime_error("Failed to open /dev/null for emergency exhaustion descriptor reservation");
    }
    if (::fcntl(_exhaustion_fd, F_SETFD, FD_CLOEXEC) < 0) {
        throw std::runtime_error(std::string("fcntl(_exhaustion_fd, FD_CLOEXEC) error: ") + ::strerror(errno));
    }
}

// Binds one listening socket per server block and watches it for readability;
// a readable listening socket means a client is waiting to be accepted.
void EventLoop::setupListeners() {
    for (size_t i = 0; i < _servers.size(); i++) {
        Server* config = _servers[i];

        std::stringstream ss;
        ss << config->getListen();

        ListenSocket* listener = new ListenSocket(config->getHost(), ss.str());

        if (listener->setup() == false) {
            delete listener;
            continue ;
        }

        int fd = listener->getServerSocket();
        _listeners.push_back(listener);
        _server_sockets[fd] = config;

        if (epollAdd(fd, EPOLLIN) == false) {
            throw std::runtime_error(std::string("epoll_ctl error: ") + ::strerror(errno));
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

bool EventLoop::processClientEvent(Connection* conn, int current_fd, uint32_t events) {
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

    // Request still incomplete: keep waiting for the rest of it instead of
    // asking for writability we have nothing to write to yet.
    if (!conn->isResponseReady() && conn->getWriteOffset() == 0 && current_fd == conn->getFd()) {
        epollMod(current_fd, EPOLLIN);
    }
    return true;
}

// Both ends of the CGI are pipes, so they go through the same epoll as the
// sockets: we read the script's output and write its body only when told to.
// Both map back to the owning Connection, which is how dispatchEvent() finds it.
void EventLoop::registerCgiFds(Connection* conn) {
    int read_fd = conn->getCgiReadFd();
    int write_fd = conn->getCgiWriteFd();

    _connections[read_fd] = conn;
    _connections[write_fd] = conn;

    epollAdd(read_fd, EPOLLIN);
    epollAdd(write_fd, EPOLLOUT);

    conn->clearNewCgiFds();
}

// The response is ready: start watching the client socket for writability.
// EPOLLIN stays on unless the peer already closed its side, so a pipelined
// request can keep arriving while this response is still being sent.
void EventLoop::registerResponseReady(Connection* conn) {
    uint32_t events = EPOLLOUT;

    if (conn->getReadClosed() == false) {
        events |= EPOLLIN;
    }
    epollMod(conn->getFd(), events);
}

// The heart of the server. Each turn of the loop performs the same four steps:
//
//   1. waitConnections()   block on the single epoll_wait() until at least one
//                          descriptor is ready, or the timeout expires
//   2. dispatchEvents()    serve every descriptor epoll reported as ready
//   3. expireConnections() time out stalled clients/CGIs, then destroy the
//                          connections marked for closing during step 2
//   4. sweepZombies()      reap the CGI children that already exited
//
// Nothing outside of step 1 ever blocks, so a slow client can never stall the
// others: every read and write happens only on a descriptor epoll just said
// was ready.
void EventLoop::run() {
    g_running = true;
    init();

    while (g_running) {
        waitConnections();
        dispatchEvents();
        expireConnections();
        sweepZombies();
    }
}

// Step 2: walk the batch epoll_wait() filled in, one descriptor at a time.
// A failure while serving one client drops that client only; the loop and every
// other connection survive.
void EventLoop::dispatchEvents() {
    _unregistered_fds.clear();

    for (int n = 0; n < _nfds; ++n) {
        int fd = _events[n].data.fd;

        // Serving an earlier descriptor of this same batch may have closed or
        // unregistered this one: its event is stale, the Connection behind it
        // may already be gone.
        if (_to_close.count(fd) || _unregistered_fds.count(fd)) {
            continue ;
        }
        try {
            dispatchEvent(fd, _events[n].events);
        } catch (const std::exception &e) {
            std::cerr << "webserv: recovered, dropping fd " << fd << ": " << e.what() << std::endl;
            dropConnection(fd);
        } catch (...) {
            std::cerr << "webserv: recovered, dropping fd " << fd << std::endl;
            dropConnection(fd);
        }
    }
}

// A ready descriptor is one of three things: a listening socket with a client
// waiting, or one of the three descriptors a connection owns (its client
// socket, the CGI pipe it reads from, the CGI pipe it writes to).
void EventLoop::dispatchEvent(int fd, uint32_t events) {
    if (_server_sockets.count(fd)) {
        handleNewConnection(fd);
        return ;
    }

    std::map<int, Connection *>::iterator it = _connections.find(fd);
    if (it == _connections.end()) {
        std::cerr << "missing epoll event fd " << fd << std::endl;
        return ;
    }

    Connection *conn = it->second;
    if (processClientEvent(conn, fd, events) == false) {
        return ;
    }

    // Serving the event may have forked a CGI, whose pipes now need watching,
    // and may have completed the response, so the client socket has to be
    // switched over to EPOLLOUT.
    if (conn->hasNewCgiFds() == true) {
        registerCgiFds(conn);
    }
    if (conn->isResponseReady() == true) {
        registerResponseReady(conn);
    }
}

// Step 3: closing is always deferred to here. Destroying a Connection while its
// events are still being dispatched would leave dangling pointers in the batch.
void EventLoop::expireConnections() {
    try {
        checkTimeOuts();
        closeConnection();
    } catch (const std::exception &e) {
        std::cerr << "webserv: recovered in cleanup: " << e.what() << std::endl;
    }
}

void EventLoop::handleNewConnection(int server_fd) {
    ListenSocket* listener = NULL;
    for (size_t i = 0; i < _listeners.size(); ++i) {
        if (_listeners[i]->getServerSocket() == server_fd) {
            listener = _listeners[i];
            break;
        }
    }
    
    if (!listener) return;
    
    Server* current_server = _server_sockets[server_fd];
    int client_fd = listener->createClientSocket();
    if (client_fd == -1) {
        if (_exhaustion_fd != -1) {
            ::close(_exhaustion_fd);
            _exhaustion_fd = -1;
            listener->dropPendingConnection();
            _exhaustion_fd = ::open("/dev/null", O_RDONLY);
            if (_exhaustion_fd != -1) {
                ::fcntl(_exhaustion_fd, F_SETFD, FD_CLOEXEC);
            }
        }
        return;
    }

    Connection *new_connection = new Connection(client_fd, current_server, this);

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
    if (it == _connections.end())
        return;
    try {
        connectionToClose(*it->second);
    } catch (...) {
    }
}

void EventLoop::closeConnection() {
    std::set<int>::iterator init = _to_close.begin();
    std::set<int>::iterator end = _to_close.end();

    for (; init != end; init++) {
        int fd = *init;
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
    time_t new_time = time(NULL);
    std::vector<Connection*> timed_out_cgi;
    std::vector<Connection*> timed_out_idle;
    
    std::map<int, Connection *>::iterator i = _connections.begin();
    for (; i != _connections.end(); i++) {
        if (_to_close.count(i->first))
            continue;
        if (i->first == i->second->getFd()) {
            if (i->second->isCgiActive() == true && i->second->isCgiTimedOut(new_time) == true) {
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
        Connection* conn = timed_out_idle[j];
        if (conn->isRequestStarted() && !conn->isRequestCompleted()) {
            conn->handleIdleTimedOut();
            registerResponseReady(conn);
        } else {
            connectionToClose(*conn);
        }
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
