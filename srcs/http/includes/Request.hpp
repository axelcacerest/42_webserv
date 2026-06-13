#ifndef REQUEST_HPP
#define REQUEST_HPP

#include <string>
#include <map>

//state machine definition
enum RequestState {
    STATE_REQUEST_LINE, //waiting "GET / HTTP/1.1\r\n"
    STATE_HEADERS,      // waiting "Host: localhost\r\n..."
    STATE_BODY,         // Waiting content (if POST method)
    STATE_COMPLETE,     // request is ready
    STATE_ERROR         // something went wrong
};

class Request {
private:
    RequestState                        _state;
    int                                 _statusCode;
    std::string                         _rawBuffer;  

    std::string                         _method;
    std::string                         _uri;
    std::string                         _version;
    std::map<std::string, std::string>  _headers;
    
    std::string                         _body;
    size_t                              _contentLength;
    size_t                              _bodyBytesRead;

    void parseRequestLine();
    void parseHeaders();
    void parseBody();

public:
    Request();
    Request(const Request& other);
    Request& operator=(const Request& other);
    ~Request();

    void feed(const std::string& chunk); 

    RequestState getState() const;
    int          getStatusCode() const;
    std::string  getMethod() const;
    std::string  getUri() const;
    std::string  getHeader(const std::string& key) const;
    std::string  getBody() const;
};

#endif