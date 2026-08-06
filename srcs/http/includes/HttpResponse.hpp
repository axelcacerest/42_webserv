#ifndef HTTP_RESPONSE_HPP
#define HTTP_RESPONSE_HPP

#include <fcntl.h>
#include <unistd.h>

#include <cctype>
#include <cstddef>
#include <ctime>
#include <map>
#include <string>
#include <vector>

class HttpResponse {
   private:
    void                               applyDefaultHeaders();
    std::string                        emitHead();
    int                                _statusCode;
    std::string                        _reasonPhrase;
    std::map<std::string, std::string> _headers;
    std::string                        _body;
    std::string                        _serialized;
    std::string                        _serialized_headers;
    std::string                        _version;
    std::vector<std::string>           _setCookies;

   public:
    HttpResponse();
    HttpResponse(const HttpResponse& src);
    HttpResponse& operator=(const HttpResponse& rhs);
    ~HttpResponse();

    void setStatus(int code);
    void setHeader(const std::string& key, const std::string& value);
    void addSetCookie(const std::string& cookie);
    void setBody(const std::string& body);
    bool setBodyFromFile(const std::string& path);

    std::string getHeader(const std::string& key) const;

    const std::string& serialize();
    const std::string& serializeHeaders();
    void               release();
    void               adoptBody(std::string& body);
    void               takeSerialized(std::string& out);
};

#endif
