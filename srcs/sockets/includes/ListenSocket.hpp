#ifndef LISTEN_SOCKET_HPP
#define LISTEN_SOCKET_HPP

#include "headers.hpp"
#include "macros.hpp"

class ListenSocket {
   public:
    ListenSocket();
    ListenSocket(std::string const &host, std::string const &port);
    ~ListenSocket();

    int         getServerSocket() const;
    std::string getHost() const;
    std::string getPort() const;
    int         createClientSocket(struct sockaddr_in &peer_address) const;
    void        dropPendingConnection() const;

    bool setup(void);

   private:
    ListenSocket(ListenSocket const &obj);
    ListenSocket &operator=(ListenSocket const &obj);

    void _getaddrinfo(void);
    void _socket(void);
    void _setsockopt(void);
    void _setNonBlocking(void);
    void _bind(void);
    void _listen(void);

    std::string      _host;
    std::string      _port;
    struct addrinfo *_address_info;
    struct addrinfo *_current_rp;
    int              _listen_fd;
};

#endif
