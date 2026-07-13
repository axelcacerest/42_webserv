#ifndef CGIHANDLER_HPP
#define CGIHANDLER_HPP

#include "HttpResponse.hpp"
#include "headers.hpp"
#include "macros.hpp"
#include <map>

struct CgiPipes {
    int inWrite;
    int outRead;
    pid_t pid;
};

class CgiHandler {
  public:
    CgiHandler();
    ~CgiHandler();

    CgiPipes start(const std::string &scriptPath, const std::string &interp,
                   std::map<std::string, std::string> &env);

    bool isTimedOut(time_t now) const;

    static std::map<std::string, std::string>
    std::map<std::string, std::string> CgiHandler::buildCgiEnv(
    const std::string &method, const std::string &pathInfo,
    const std::string &scriptPath, const std::string &queryString,
    const std::map<std::string, std::string> &requestHeaders,
    size_t contentLength, const std::string& serverName, int serverPort,
    const std::string& clientIp, const std::string& pathTranslated);

    void onWritable(const std::string &body);
    void onReadable();

    bool outputComplete() const;
    void reap(bool killChild);

    HttpResponse buildResponse() const;

    bool isWriteComplete(const std::string &body) const;
    void closeStdin();
    void closeStdout();

    std::string getOutput() const;
  	pid_t getPid() const;
    bool getHasError() const;

  private:
    pid_t _pid;
    int _in_write;
    int _out_read;
    std::string _output;
    size_t _body_offset;
    bool _eof;
    bool _error;
    time_t _start;
};

#endif
