#include "../includes/Request.hpp"
#include <cstddef>
#include <cstdlib>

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

void Request::parseRequestLine() {
    size_t pos = _rawBuffer.find("\r\n");
    if (pos == std::string::npos) {
        if (_rawBuffer.length() > 8192) {
            _statusCode = 414;
            _state = STATE_ERROR;
        }
        return ;
    }
    std::string line = _rawBuffer.substr(0, pos + 2);
    size_t space1 = line.find(' ');
    size_t space2 = line.find(' ', space1 + 1);

    if (space1 == std::string::npos && space2 == std::string::npos) {
            _statusCode = 414;
            _state = STATE_ERROR;
            return ;
        }

    _method = line.substr(0, space1);
    _uri = line.substr(space1 + 1, space2 - space1 - 1);
    _version = line.substr(space2 + 1);

    if (_version != "HTTP/1.1") {
        _statusCode = 505;
        _state = STATE_ERROR;
        return;
    }
    _state = STATE_HEADERS;
}

void Request::parseHeaders() {
    size_t pos;

    while ((pos = _rawBuffer.find("\r\n")) != std::string::npos) {
        if (pos == 0)
            _rawBuffer.erase(0, 2);
        std::string lengthStr = getHeader("Content-Length");
        if (!lengthStr.empty()) {
            _contentLength = std::atoi(lengthStr.c_str());
            _state = STATE_BODY;
        }
        else if (getHeader("Transfer-Encoding") == "chunked") {
            // chunking logic 
            _state = STATE_BODY;
        }
        else {
            _state = STATE_COMPLETE;
        }
        return ;
    }
    std::string line = _rawBuffer.substr(0, pos);
    _rawBuffer.erase(0, pos + 2);
    size_t colonPos = line.find(':');
    if (colonPos != std::string::npos) {
        std::string key = line.substr(0, colonPos);
        std::string value = line.substr(colonPos + 1);
        size_t start = line.find_first_not_of('\t');
        if (start != std::string::npos){
            value = value.substr(start);
        }
        _headers[key] = value;
    }
    if (_rawBuffer.length() > 16384) {
        _statusCode = 431;
        _state = STATE_ERROR;
    }
}