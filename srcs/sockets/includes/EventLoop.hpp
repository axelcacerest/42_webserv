#ifndef EVENTLOOP_HPP
#define EVENTLOOP_HPP

#include "Connection.hpp"
#include "Server.hpp"
#include "headers.hpp"
#include "macros.hpp"
#include "RouterMockDeps.hpp"

class EventLoop {
  public:
    EventLoop();
    ~EventLoop();
    void init();
    void run();
    void waitConnections();
    void handleNewServer();
    void handleNewConnection();
    void connectionToClose(Connection &conn);
    void closeConnection();
	void checkTimeOuts();

  private:
    EventLoop(EventLoop const &obj);
    EventLoop &operator=(EventLoop const &obj);

    bool processClientEvent(Connection* conn, int current_fd, uint32_t events);
    void registerCgiFds(Connection* conn);
    void registerResponseReady(Connection* conn);
    void sweepZombies();
    // TODO: pendig to change/refactor
    Server _server;
    int _server_socket;
    int _client;
    struct epoll_event _ev;
    struct epoll_event _events[MAX_EVENTS];
    int _nfds;
    ///
    int _epoll_fd;
    std::map<int, Connection *> _connections;
    std::set<int> _to_close;
    bool running;
	std::vector<pid_t> _zombie_pids;
    ServerBlock _server_config;
};

#endif
