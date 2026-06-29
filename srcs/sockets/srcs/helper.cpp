#include "Server.hpp"

void print_addrinfo(const struct addrinfo *ai) {
    if (!ai)
        return;
    std::cout << "ai_flags: " << ai->ai_flags << std::endl
              << "ai_family: " << ai->ai_family << std::endl
              << "ai_socktype: " << ai->ai_socktype << std::endl
              << "ai_protocol: " << ai->ai_protocol << std::endl
              << "ai_addrlen: " << ai->ai_addrlen << std::endl
              << "ai_canonname: "
              << (ai->ai_canonname ? ai->ai_canonname : "(null)") << std::endl;
    if (ai->ai_family == AF_INET && ai->ai_addr) {
        struct sockaddr_in *ipv4 =
            reinterpret_cast<struct sockaddr_in *>(ai->ai_addr);
        const unsigned char *bytes =
            reinterpret_cast<const unsigned char *>(&(ipv4->sin_addr));

        std::cout << "address: " << static_cast<int>(bytes[0]) << "."
                  << static_cast<int>(bytes[1]) << "."
                  << static_cast<int>(bytes[2]) << "."
                  << static_cast<int>(bytes[3]) << std::endl
                  << "port: " << ::ntohs(ipv4->sin_port) << std::endl;
    }
    std::cout << "---" << std::endl;
    ;
}

void test_response(int cp) {
    std::string body = "<html><body><h1>Hello Webserv!</h1></body></html>";
    std::string response = "HTTP/1.1 200 OK\r\n"
                           "Content-Type: text/html\r\n"
                           "Content-Length: "
                           "49"
                           "\r\n"
                           "Connection: keep-alive\r\n"
                           "Server: webserv/1.0\r\n"
                           "\r\n" +
                           body;

    if (::send(cp, response.c_str(), response.size(), 0) == -1) {
        if (errno == EPIPE) {
            std::cerr << "Client disconnected (EPIPE)." << std::endl;
        }
        std::cerr << "send error: " << ::strerror(errno) << std::endl;
    }
}

void print_addrinfo_list(const struct addrinfo *head) {
    const struct addrinfo *cur = head;
    while (cur) {
        print_addrinfo(cur);
        cur = cur->ai_next;
    }
}

bool set_fcntl(int fd) {
    if (::fcntl(fd, F_SETFL, O_NONBLOCK) < 0)
        return (false);
    return (true);
}
