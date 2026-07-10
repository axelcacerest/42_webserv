#ifndef CONNECTION_HPP
#define CONNECTION_HPP

#include "CgiHandler.hpp"
#include "HttpResponse.hpp"
#include "Request.hpp"
#include "RouterMockDeps.hpp"
#include "headers.hpp"
#include "macros.hpp"
#include <ctime>

class Connection {
  public:
    Connection(int fd, ServerBlock const *config);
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
    const std::vector<int> &getRegisteredFds() const;
    pid_t getCgiPid() const;

    bool isCgiActive() const;
    bool isCgiTimedOut(time_t now) const;
    void handleCgiTimedOut();
    bool Connection::isIdleTimedOut(time_t now) const;
	  void Connection::handleIdleTimedOut();
    void reset();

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
    const ServerBlock *_config;
    std::vector<int> _registered_fds;
    time_t _last_activity;
};

#endif
