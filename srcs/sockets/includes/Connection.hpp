#ifndef CONNECTION_HPP
#define CONNECTION_HPP

#include "CgiHandler.hpp"
#include "HttpResponse.hpp"
#include "Request.hpp"
#include "Server.hpp"
#include "headers.hpp"

class EventLoop;
struct HandlerResult;

class Connection {
   public:
    Connection(int fd, const struct sockaddr_in &peer_address,
               const std::vector<Server *> *configs, EventLoop *loop);
    ~Connection();

    int                     getFd() const;
    size_t                  getWriteOffset() const;
    bool                    isRequestStarted() const;
    bool                    isRequestCompleted() const;
    bool                    handleRead(int fd);
    bool                    handleWrite(int fd);
    bool                    isResponseReady() const;
    int                     getCgiReadFd() const;
    int                     getCgiWriteFd() const;
    bool                    hasNewCgiFds() const;
    void                    clearNewCgiFds();
    const std::vector<int> &getRegisteredFds() const;

    bool isCgiActive() const;
    bool isCgiTimedOut(time_t now) const;
    void handleCgiTimedOut();
    bool isIdleTimedOut(time_t now) const;
    void handleIdleTimedOut();
    void reset();
    void forceKillCgi();
    void handleCgiError();
    bool getReadClosed() const;

   private:
    Connection();
    Connection(Connection const &obj);
    Connection &operator=(Connection const &obj);

    bool        handleRequest(void);
    bool        handleResponse(void);
    void        clearCgi(void);
    void        processReadyRequest(void);
    void        selectVirtualHost(void);
    std::string getHostName(void) const;
    bool hasServerName(const Server *server, const std::string &host) const;
    void startCgi(const HandlerResult &res);
    std::string                  resolveDocRoot(const HandlerResult &res) const;
    void                         buildError(int code);
    int                          _fd;
    std::string                  _write_buff;
    size_t                       _write_offset;
    Request                      _req;
    HttpResponse                 _res;
    CgiHandler                   _cgi;
    bool                         _cgi_active;
    bool                         _new_cgi_fds;
    const std::vector<Server *> *_configs;
    const Server                *_config;
    std::vector<int>             _registered_fds;
    time_t                       _last_activity;
    EventLoop                   *_loop;
    bool                         _read_closed;
    std::string                  _new_session_cookie;
    std::string                  _client_ip;
};

#endif
