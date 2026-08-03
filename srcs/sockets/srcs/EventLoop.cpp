#include "EventLoop.hpp"
#include <cstddef>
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

void EventLoop::init() {
    _epoll_fd = ::epoll_create(EPOLL_SIZE);

    if (_epoll_fd < 0) {
        throw std::runtime_error(std::string("epoll_create() error: ") + ::strerror(errno));
    }
    if (::fcntl(_epoll_fd, F_SETFD, FD_CLOEXEC) < 0) {
        ::close(_epoll_fd);
        throw std::runtime_error(std::string("fcntl(_epoll_fd, FD_CLOEXEC) error: ") + ::strerror(errno));
    }

    _exhaustion_fd = ::open("/dev/null", O_RDONLY);
    if (_exhaustion_fd < 0) {
        ::close(_epoll_fd);
        throw std::runtime_error("Failed to open /dev/null for emergency exhaustion descriptor reservation");
    }
    if (::fcntl(_exhaustion_fd, F_SETFD, FD_CLOEXEC) < 0) {
        ::close(_exhaustion_fd);
        ::close(_epoll_fd);
        throw std::runtime_error(std::string("fcntl(_exhaustion_fd, FD_CLOEXEC) error: ") + ::strerror(errno));
    }

    for (size_t i = 0; i < _servers.size(); i++) {
        Server* config = _servers[i];
        
        std::stringstream ss;
        ss << config->getListen();
       
		bool already_listening = false;
		int existing_fd = -1;
		for (size_t j = 0; j < _listeners.size(); ++j) {
			if (_listeners[j]->getHost() == config->getHost() && _listeners[j]->getPort() == ss.str()) {
				already_listening = true;
				existing_fd = _listeners[j]->getServerSocket();
				break ;
			}
		}

		if (already_listening) {
			_server_sockets[existing_fd].push_back(config);
			continue ;
		}


        ListenSocket* listener = new ListenSocket(config->getHost(), ss.str());
        
        if (listener->setup()) {
            int fd = listener->getServerSocket();
            _listeners.push_back(listener);

			_server_sockets[fd].push_back(config);
   
			struct epoll_event ev;
            ::memset(&ev, 0, sizeof(ev));
            ev.events = EPOLLIN;
            ev.data.fd = fd;
            if (::epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, fd, &ev) < 0) {
                throw std::runtime_error(std::string("epoll_ctl error: ") + ::strerror(errno));
            }
        } else {
            delete listener;
        }
    }

	if (_listeners.empty() == true) {
		throw std::runtime_error("No listeners.");
	}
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

    if (!conn->isResponseReady() && conn->getWriteOffset() == 0 && current_fd == conn->getFd()) {
        struct epoll_event ev;
        ::memset(&ev, 0, sizeof(ev));
        ev.events = EPOLLIN;
        ev.data.fd = current_fd;
        ::epoll_ctl(_epoll_fd, EPOLL_CTL_MOD, current_fd, &ev);
    }
    return true;
}

void EventLoop::registerCgiFds(Connection* conn) {
    int read_fd = conn->getCgiReadFd();
    int write_fd = conn->getCgiWriteFd();

    _connections[read_fd] = conn;
    _connections[write_fd] = conn;

    struct epoll_event ev;
    ::memset(&ev, 0, sizeof(ev));
    ev.events = EPOLLIN;
    ev.data.fd = read_fd;
    ::epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, read_fd, &ev);

    ev.events = EPOLLOUT;
    ev.data.fd = write_fd;
    ::epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, write_fd, &ev);

    conn->clearNewCgiFds();
}

void EventLoop::registerResponseReady(Connection* conn) {
    struct epoll_event ev;
    ::memset(&ev, 0, sizeof(ev));
    ev.events = EPOLLOUT;
    if (conn->getReadClosed() == false) {
        ev.events |= EPOLLIN;
    }
    ev.data.fd = conn->getFd();
    ::epoll_ctl(_epoll_fd, EPOLL_CTL_MOD, conn->getFd(), &ev);
}

void EventLoop::run() {
    int current_fd;
    struct epoll_event current_event;
    _nfds = -1;
    g_running = true;

    init();
    while (g_running) {
        waitConnections();
        _unregistered_fds.clear();
        for (int n = 0; n < _nfds; ++n) {
            current_event = _events[n];
            current_fd = current_event.data.fd;
            try {
                if (_to_close.count(current_fd) || _unregistered_fds.count(current_fd)) {
                    continue;
                }

                if (_server_sockets.count(current_fd)) {
                    handleNewConnection(current_fd);
                } else {
                    std::map<int, Connection *>::iterator it = _connections.find(current_fd);
                
                    if (it == _connections.end()) {
                        std::cerr << "missing epoll event fd " << current_fd << std::endl;
                        continue ;
                    }

                    Connection *conn = it->second;
                    if (processClientEvent(conn, current_fd, current_event.events) == true) {
                        if (conn->hasNewCgiFds() == true) {
                            registerCgiFds(conn);
                        }
                        if (conn->isResponseReady() == true) {
                            registerResponseReady(conn);
                        }
                    }
                }
            } catch (const std::exception &e) {
                std::cerr << "webserv: recovered, dropping fd " << current_fd << ": " << e.what() << std::endl;
                dropConnection(current_fd);
            } catch (...) {
                std::cerr << "webserv: recovered, dropping fd " << current_fd << std::endl;
                dropConnection(current_fd);
            }
        }
        try {
            checkTimeOuts();
            closeConnection();
        } catch (const std::exception &e) {
            std::cerr << "webserv: recovered in cleanup: " << e.what() << std::endl;
        }
        sweepZombies();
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
    
	const std::vector<Server*>&current_servers = _server_sockets[server_fd];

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

    Connection *new_connection = new Connection(client_fd, &current_servers, this);

    struct epoll_event ev;
    ::memset(&ev, 0, sizeof(ev));
    ev.events = EPOLLIN;
    ev.data.fd = client_fd;
    if (::epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, client_fd, &ev) == -1) {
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
