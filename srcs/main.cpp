#include "webserv.hpp"
#include "EventLoop.hpp"

volatile sig_atomic_t g_running = 1;

void server_up_sighandler(int signal) {
  (void)signal;

  g_running = 0;
}

int main(int argc, char **argv) {
  EventLoop event_loop;
  std::cout << "webserv..." << std::endl;

  ::signal(SIGINT, server_up_sighandler);
  ::signal(SIGTERM, server_up_sighandler);
  ::signal(SIGPIPE, SIG_IGN);
  event_loop.run();

  std::cout << "\nServer shutdown..." << std::endl;
  return (0);
}
