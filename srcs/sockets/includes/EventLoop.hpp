#ifndef EVENTLOOP_HPP
#define EVENTLOOP_HPP

#include "Connection.hpp"
#include "ListenSocket.hpp"
#include "../../config/includes/Server.hpp" // Ajusta la ruta si es necesario para tu bloque de configuración
#include "headers.hpp"
#include "macros.hpp"
#include <vector>
#include <map>

class EventLoop {
public:
  EventLoop(std::vector<Server*> servers);
  ~EventLoop();
  void init();
  void run();
  void waitConnections();
  void handleNewConnection(int server_fd);
  void connectionToClose(Connection &conn);
  void closeConnection();
  void checkTimeOuts();

private:
  EventLoop(); // Ocultamos el constructor por defecto
  EventLoop(EventLoop const &obj);
  EventLoop &operator=(EventLoop const &obj);

  bool processClientEvent(Connection *conn, int current_fd, uint32_t events);
  void registerCgiFds(Connection *conn);
  void registerResponseReady(Connection *conn);
  void sweepZombies();
  
  std::vector<Server*> _servers;
  std::map<int, Server*> _server_sockets;
  std::vector<ListenSocket*> _listeners;
  
  int _client;
  struct epoll_event _ev;
  struct epoll_event _events[MAX_EVENTS];
  int _nfds;
  int _epoll_fd;
  
  std::map<int, Connection *> _connections;
  std::set<int> _to_close;
  bool running;
  std::vector<pid_t> _zombie_pids;
};

#endif