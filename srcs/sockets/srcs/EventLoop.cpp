#include "EventLoop.hpp"
#include <exception>
#include <stdexcept>
#include <sys/epoll.h>
#include <sstream>

EventLoop::EventLoop(std::vector<Server*> servers)
    : _servers(servers),
      _client(-1),
      _nfds(0),
      _epoll_fd(-1),
      running(false) {}

EventLoop::~EventLoop() {
	std::set<Connection*> deleted_conns;
    std::map<int, Connection *>::iterator it = _connections.begin();
    
    for (; it != _connections.end(); ++it) {
        if (deleted_conns.find(it->second) == deleted_conns.end()) {
            int cgi_pid = it->second->getCgiPid();
            if (cgi_pid != -1) {
                ::kill(cgi_pid, SIGKILL);
                ::waitpid(cgi_pid, NULL, 0);
            }
            deleted_conns.insert(it->second);
            delete it->second;
        }
    }
    _connections.clear();

    for (size_t i = 0; i < _zombie_pids.size(); i++) {
        ::kill(_zombie_pids[i], SIGKILL);
        ::waitpid(_zombie_pids[i], NULL, 0);
    }
    _zombie_pids.clear();
    
    if (_epoll_fd != -1)
        ::close(_epoll_fd);
        
    for (size_t i = 0; i < _listeners.size(); i++) {
        delete _listeners[i];
    }
    _listeners.clear();
}

void EventLoop::init() {
    _epoll_fd = ::epoll_create(10);

    if (_epoll_fd < 0) {
        throw std::runtime_error(std::string("epoll_create() error: ") + ::strerror(errno));
    }

    for (size_t i = 0; i < _servers.size(); i++) {
        Server* config = _servers[i];
        
        std::stringstream ss;
        ss << config->getListen();
        
        ListenSocket* listener = new ListenSocket(config->getHost(), ss.str());
        
        if (listener->setup()) {
            int fd = listener->getServerSocket();
            _listeners.push_back(listener);
            _server_sockets[fd] = config;
            
            _ev.events = EPOLLIN;
            _ev.data.fd = fd;
            if (::epoll_ctl(_epoll_fd, EPOLL_CTL_ADD, fd, &_ev) < 0) {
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
    if (_nfds == -1) {
        std::cout << "epoll wait error: " << ::strerror(errno) << std::endl;
    }
}

bool EventLoop::processClientEvent(Connection* conn, int current_fd, uint32_t events) {
    int old_read_fd = conn->getCgiReadFd();
    int old_write_fd = conn->getCgiWriteFd();

    if ((events & EPOLLERR) || (events & EPOLLHUP)) {
        if (current_fd == conn->getCgiWriteFd()) {
            ::epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, current_fd, NULL);
            connectionToClose(*conn);
            return false;
        }
    }
    
    if ((events & EPOLLIN) || (events & EPOLLHUP) || (events & EPOLLERR)) {
        if (conn->handleRead(current_fd) == false) {
            connectionToClose(*conn);
            return false;
        }
    }

    if (events & EPOLLOUT) {
        if (conn->handleWrite(current_fd) == false) {
            connectionToClose(*conn);
            return false;
        }
    }

    if (old_read_fd != -1 && conn->getCgiReadFd() == -1) {
        ::epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, old_read_fd, NULL);
        _connections.erase(old_read_fd);
    }
    if (old_write_fd != -1 && conn->getCgiWriteFd() == -1) {
        ::epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, old_write_fd, NULL);
        _connections.erase(old_write_fd);
    }

    if (conn->getWriteOffset() == 0 && current_fd == conn->getFd()) {
        _ev.events = EPOLLIN;
        _ev.data.fd = current_fd;
        ::epoll_ctl(_epoll_fd, EPOLL_CTL_MOD, current_fd, &_ev);
    }
    return true;
}

void EventLoop::registerCgiFds(Connection* conn) {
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

void EventLoop::registerResponseReady(Connection* conn) {
    _ev.events = EPOLLOUT;
    _ev.data.fd = conn->getFd();
    ::epoll_ctl(_epoll_fd, EPOLL_CTL_MOD, conn->getFd(), &_ev);
}

void EventLoop::run() {
    int current_fd;
    struct epoll_event current_event;
    _nfds = -1;
    g_running = true;

    init();
    while (g_running) {
        waitConnections();
        for (int n = 0; n < _nfds; ++n) {
            current_event = _events[n];
            current_fd = current_event.data.fd;

            if (_to_close.count(current_fd)) {
                continue;
            }

            if (_server_sockets.count(current_fd)) {
                handleNewConnection(current_fd);
            } else {
                std::map<int, Connection *>::iterator it = _connections.find(current_fd);
               
                if (it == _connections.end()) {
                    ::epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, current_fd, NULL);
                    ::close(current_fd);
                    continue ;
                }

                Connection *conn = it->second;
                if (processClientEvent(conn, current_fd, current_event.events)) {
                    if (conn->hasNewCgiFds()) {
                        registerCgiFds(conn);
                    }
                    if (conn->isResponseReady()) {
                        registerResponseReady(conn);
                    }
                }
            }
        }
		checkTimeOuts();
        closeConnection();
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
    
    _client = listener->createClientSocket();
    if (_client == -1)
        return;

    Server* current_server = _server_sockets[server_fd];
    Connection *new_connection = new Connection(_client, current_server);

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
        Connection *current_conn = _connections[fd];
        int cgi_pid = current_conn->getCgiPid();

        if (cgi_pid != -1) {
            _zombie_pids.push_back(cgi_pid);
            ::kill(cgi_pid, SIGKILL);
        }

        std::vector<int> const &registered = current_conn->getRegisteredFds();
        for (size_t i = 0; i < registered.size(); i++) {
            int target_fd = registered.at(i);

            if (target_fd != -1 &&
                _connections.find(target_fd) != _connections.end() &&
                _connections[target_fd] == current_conn) {
                ::epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, target_fd, NULL);
                if (target_fd == fd)
                    ::close(target_fd);
                _connections.erase(target_fd);
            }
        }
        delete current_conn;
    }
    _to_close.clear();
}

void EventLoop::checkTimeOuts() {
	time_t new_time = time(NULL);
	std::map<int, Connection *>::iterator i = _connections.begin();

	for (; i != _connections.end(); i++) {
		if (_to_close.count(i->first))
			continue;
		if (i->first == i->second->getFd()) {
			if (i->second->isCgiActive() && i->second->isCgiTimedOut(new_time)) {
				int old_read_fd = i->second->getCgiReadFd();
				int old_write_fd = i->second->getCgiWriteFd();
				
				i->second->handleCgiTimedOut();
				registerResponseReady(i->second);

				if (old_read_fd != -1) {
					::epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, old_read_fd, NULL);
					_connections.erase(old_read_fd);
				}
				if (old_write_fd != -1) {
					::epoll_ctl(_epoll_fd, EPOLL_CTL_DEL, old_write_fd, NULL);
					_connections.erase(old_write_fd);
				}
			} else if (i->second->isIdleTimedOut(new_time)) {
                std::cout << "Client " << i->second->getFd() << " idle timeout." << std::endl;
				if (i->second->isRequestCompleted() == false) {
					i->second->handleIdleTimedOut();
					registerResponseReady(i->second);
				} else {
					std::cerr << "closing the connection" << std::endl;
					connectionToClose(*(i->second));
				}
            }
		}
	}
}


void EventLoop::sweepZombies() {
    for (int i = _zombie_pids.size() - 1; i >= 0; i--) {
        pid_t res = ::waitpid(_zombie_pids[i], NULL, WNOHANG);
        if (res == _zombie_pids[i] || res == -1) {
            _zombie_pids.erase(_zombie_pids.begin() + i);
        }
    }
}
