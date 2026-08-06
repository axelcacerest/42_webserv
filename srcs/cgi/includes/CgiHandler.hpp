#ifndef CGIHANDLER_HPP
#define CGIHANDLER_HPP

#include <map>

#include "HttpResponse.hpp"
#include "headers.hpp"
#include "http.hpp"
#include "macros.hpp"

class CgiHandler {
   public:
    CgiHandler();
    ~CgiHandler();

    bool start(const std::string &scriptPath, const std::string &interp,
               std::map<std::string, std::string> &env, long timeout,
               const std::vector<int> &inherited_fds);

    bool isTimedOut(time_t now) const;

    static std::map<std::string, std::string> buildCgiEnv(
        const std::string &method, const std::string &pathInfo,
        const std::string &scriptPath, const std::string &queryString,
        const std::map<std::string, std::string> &requestHeaders,
        size_t contentLength, const std::string &serverName, int serverPort,
        const std::string &clientIp, const std::string &scriptUri,
        const std::string &documentRoot, const std::string &htppVersion);

    void onWritable(const std::string &body);
    void onReadable();

    bool outputComplete() const;
    void killCgi();

    void buildResponse(HttpResponse &response);

    bool isWriteComplete(const std::string &body) const;
    void closeStdin();
    void closeStdout();
    void reset();

    pid_t getPid() const;
    bool  getHasError() const;
    int   getInWriteFd() const;
    int   getOutReadFd() const;
    bool  isValidResponse() const;

   private:
    CgiHandler(CgiHandler const &obj);
    CgiHandler &operator=(CgiHandler const &obj);

    pid_t       _pid;
    int         _in_write;
    int         _out_read;
    std::string _output;
    size_t      _body_offset;
    bool        _eof;
    bool        _error;
    time_t      _start;
    long        _timeout;
};

#endif
