#include <csignal>
#include <fstream>
#include <iostream>
#include <vector>

#include "EventLoop.hpp"
#include "Parser.hpp"
#include "SessionManager.hpp"
#include "http/includes/SessionManager.hpp"

volatile sig_atomic_t g_running = 1;

void server_up_sighandler(int signal) {
    (void)signal;
    g_running = 0;
}

int main(int argc, char** argv) {
    std::cout << "webserv..." << std::endl;

    ::signal(SIGINT, server_up_sighandler);
    ::signal(SIGTERM, server_up_sighandler);
    ::signal(SIGPIPE, SIG_IGN);

    if (argc > 2) {
        std::cerr << "Usage: " << argv[0] << " [config_file]" << std::endl;
        return 1;
    }

    std::string   config_path = (argc == 2) ? argv[1] : "conf/default.conf";
    std::ifstream file(config_path.c_str());
    if (!file.is_open()) {
        std::cerr << "Fatal Error: Could not open config file " << config_path
                  << std::endl;
        return 1;
    }

    try {
        Parser parser;
        parser.setTokenizer(file);
        parser.createServers();
        file.close();

        std::vector<Server*> server_ptrs;
        std::vector<Server>& servers = parser.getServers();
        for (size_t i = 0; i < servers.size(); ++i) {
            server_ptrs.push_back(&servers[i]);
            std::cout << "Listening on http://" << servers[i].getHost() << ":"
                      << servers[i].getListen() << std::endl;
        }

        SessionManager::getInstance();
        EventLoop event_loop(server_ptrs);
        event_loop.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal Error: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "\nServer shutdown..." << std::endl;
    return (0);
}
