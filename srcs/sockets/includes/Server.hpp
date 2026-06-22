#ifndef SERVER_HPP
#define SERVER_HPP

#include "headers.hpp"
#include "macros.hpp"

extern volatile sig_atomic_t g_running;

class Server {
  public:
    Server();
    Server(std::string const &host, std::string const &port);
    ~Server();

    int getServerSocket() const;
    int createClientSocket() const;

    bool setup(void);

  private:
    Server(Server const &obj);
    Server &operator=(Server const &obj);

    void _getaddrinfo(void);
    void _socket(void);
    void _setsockopt(void);
    void _setNonBlocking(void);
    void _bind(void);
    void _listen(void);

    std::string _host;
    std::string _port;
    struct addrinfo *_address_info;
    struct addrinfo *_current_rp;
    int _listen_fd;
};

#endif
