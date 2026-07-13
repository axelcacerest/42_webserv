#include "webserv.hpp"
#include "EventLoop.hpp"

volatile sig_atomic_t g_running = 1;

void server_up_sighandler(int signal) {
  (void)signal;

  g_running = 0;
}

int main(int argc, char **argv) {
  (void)argc;
  (void)argv;
  std::cout << "webserv..." << std::endl;

  ::signal(SIGINT, server_up_sighandler);
  ::signal(SIGTERM, server_up_sighandler);
  ::signal(SIGPIPE, SIG_IGN);
  try {
    EventLoop event_loop;
    event_loop.run();
  } catch (const std::exception& e) {
    std::cerr << "Fatal Error: " << e.what() << std::endl;
    return 1;
  }

  std::cout << "\nServer shutdown..." << std::endl;
  return (0);
}
