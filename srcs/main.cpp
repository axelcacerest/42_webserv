#include "webserv.hpp"
#include "EventLoop.hpp"

volatile sig_atomic_t g_running = 1;

void server_up_sighandler(int signal) {
  (void)signal;

  g_running = 0;
  std::cout << "server shutdown..." << std::endl;
  usleep(500000);
  std::cout << "ok" << std::endl;
  exit(EXIT_SUCCESS);
}

int main(void) {
  EventLoop event_loop;
  std::cout << "webserv..." << std::endl;

  ::signal(SIGINT, server_up_sighandler);
  ::signal(SIGTERM, server_up_sighandler);
  ::signal(SIGPIPE, SIG_IGN);
  event_loop.run();

  return (0);
  return (0);
}
