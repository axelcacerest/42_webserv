#include "../includes/Request.hpp"

Request::Request() 
    : _state(STATE_REQUEST_LINE), 
      _statusCode(200), 
      _contentLength(0), 
      _bodyBytesRead(0) {
}

Request::Request(const Request& other) {
    *this = other;
}

Request& Request::operator=(const Request& other) {
    if (this != &other) {
        this->_state = other._state;
        this->_statusCode = other._statusCode;
        this->_rawBuffer = other._rawBuffer;
        
        this->_method = other._method;
        this->_uri = other._uri;
        this->_version = other._version;
        this->_headers = other._headers; 
        
        this->_body = other._body;
        this->_contentLength = other._contentLength;
        this->_bodyBytesRead = other._bodyBytesRead;
    }
    return *this;
}

Request::~Request() {
    _headers.clear();
}

RequestState Request::getState() const {
    return _state;
}

int Request::getStatusCode() const {
    return _statusCode;
}

std::string Request::getMethod() const {
    return _method;
}

std::string Request::getUri() const {
    return _uri;
}

std::string Request::getHeader(const std::string& key) const {
    std::map<std::string, std::string>::const_iterator it = _headers.find(key);
    
    if (it != _headers.end()) {
        return it->second;
    }
    return "";
}

std::string Request::getBody() const {
    return _body;
}

void Request::feed(const std::string& chunk) {
    _rawBuffer += chunk;
    bool processing = true;

    while (processing && _state != STATE_COMPLETE && _state != STATE_ERROR) {
        switch (_state) {
            case STATE_REQUEST_LINE:
                parseRequestLine();
                break ;
            case STATE_HEADERS:
                parseHeaders();
                break ;
            case STATE_BODY:
                parseBody();
                break ;
            default:
                processing = false;
                break ;
        }
        if (_state != STATE_COMPLETE && _state != STATE_ERROR) {
            if (_rawBuffer.find("\r\n") == std::string::npos && _state != STATE_BODY) {
                processing = false;
            }
        }
    }
}