#ifndef CONNECTION_HPP
#define CONNECTION_HPP

#include "CgiHandler.hpp"
#include "HttpResponse.hpp"
#include "Request.hpp"
#include "headers.hpp"
#include "macros.hpp"

class Connection {
  public:
    Connection(int fd);
    ~Connection();

    int getFd() const;
    std::string getReadBuff() const;
    std::string getWriteBuff() const;
    size_t getWriteOffset() const;
    bool handleRequest(void);
    bool handleResponse(void);
    bool isRequestCompleted() const;
    bool handleRead(int fd);
    bool handleWrite(int fd);
    bool isResponseReady() const;
    int getCgiReadFd() const;
    int getCgiWriteFd() const;
    bool hasNewCgiFds() const;
    void clearNewCgiFds();

  private:
    Connection();
    Connection(Connection const &obj);
    Connection &operator=(Connection const &obj);
    int _fd;
    std::string _read_buff;
    std::string _write_buff;
    size_t _write_offset;
    Request _req;
    HttpResponse _res;
    CgiHandler _cgi;
    CgiPipes _cgi_pipes;
    bool _cgi_active;
    bool _new_cgi_fds;
};

#endif
