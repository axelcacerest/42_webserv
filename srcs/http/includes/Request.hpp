#ifndef REQUEST_HPP
#define REQUEST_HPP

#include <cstddef>
#include <map>
#include <string>

#include "Server.hpp"

class Server;

// state machine definition
enum RequestState {
    STATE_REQUEST_LINE,  // waiting "GET / HTTP/1.1\r\n"
    STATE_HEADERS,       // waiting "Host: localhost\r\n..."
    STATE_BODY,          // Waiting content (if POST method)
    STATE_COMPLETE,      // request is ready
    STATE_ERROR,         // something went wrong
    STATE_CHUNKED_SIZE,  // size of data comming in segments
    STATE_CHUNKED_DATA   // wait for segmented data
};

class Request {
   private:
    RequestState _state;
    int          _statusCode;
    std::string  _rawBuffer;

    std::string                        _path;
    std::string                        _queryString;
    std::string                        _method;
    std::string                        _uri;
    std::string                        _version;
    std::map<std::string, std::string> _headers;

    std::string _body;
    size_t      _contentLength;
    size_t      _bodyBytesRead;
    size_t      _chunkSize;
    size_t      _maxBodySize;
    size_t      _headerBytesRead;

    bool processHeaderLine(const std::string &line);
    void validateHeaders(const Server *config);
    void parseRequestLine();
    void parseHeaders(const Server *config);
    void parseBody();
    void parseChunkedSize();
    void parseChunkedData();
    bool isWellFormedHttpVersion(const std::string &version) const;

   public:
    Request();
    Request(const Request &other);
    Request &operator=(const Request &other);
    ~Request();

    void         feed(const std::string &chunk, const Server *config = NULL);
    std::string  getPath() const;
    std::string  getQueryString() const;
    RequestState getState() const;
    int          getStatusCode() const;
    std::string  getMethod() const;
    std::string  getUri() const;
    std::string  getHeader(const std::string &key) const;
    std::map<std::string, std::string> getHeaders() const;
    std::string                        getVersion() const;
    const std::string                 &getBody() const;
    size_t                             getMaxBodySize() const;
    void                               setMaxBodySize(size_t size);
    std::string                        getCookie(const std::string &key) const;
    void setHeader(const std::string &key, const std::string &value);
    void dropBody();
    void reset();
};

#endif
