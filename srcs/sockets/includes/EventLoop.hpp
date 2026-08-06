#ifndef EVENTLOOP_HPP
#define EVENTLOOP_HPP

#include <map>
#include <vector>

#include "../../config/includes/Server.hpp"
#include "Connection.hpp"
#include "ListenSocket.hpp"
#include "headers.hpp"
#include "macros.hpp"

class EventLoop {
   public:
    EventLoop(std::vector<Server *> servers);
    ~EventLoop();
    void run();
    void unregisterFd(int fd);
    void collectOpenFds(std::vector<int> &out) const;

   private:
    EventLoop();
    EventLoop(EventLoop const &obj);
    EventLoop &operator=(EventLoop const &obj);

    void init();
    void createEpoll();
    void reserveExhaustionFd();
    void setupListeners();
    bool epollAdd(int fd, uint32_t events);
    bool epollMod(int fd, uint32_t events);

    void waitConnections();
    void dispatchEvents();
    void expireConnections();
    void dispatchEvent(int fd, uint32_t events);
    void handleNewConnection(int server_fd);
    void connectionToClose(Connection &conn);
    void dropConnection(int fd);
    void closeConnection();
    void checkTimeOuts();

    bool processClientEvent(Connection *conn, int current_fd, uint32_t events);
    void registerCgiFds(Connection *conn);
    void registerResponseReady(Connection *conn);
    void sweepZombies();

    std::vector<Server *>                 _servers;
    std::map<int, std::vector<Server *> > _server_sockets;
    std::vector<ListenSocket *>           _listeners;

    struct epoll_event _events[MAX_EVENTS];
    int                _nfds;
    int                _epoll_fd;
    int                _exhaustion_fd;

    std::map<int, Connection *> _connections;
    std::set<int>               _to_close;
    std::set<int>               _unregistered_fds;
};

#endif
