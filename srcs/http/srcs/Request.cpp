#include "../includes/Request.hpp"
#include <cstddef>
#include <cstdlib>

Request::Request() 
    : _state(STATE_REQUEST_LINE), 
      _statusCode(200), 
      _contentLength(0), 
      _bodyBytesRead(0) {
}

Request::Request(const Request& src) {
    *this = src;
}

Request& Request::operator=(const Request& rhs) {
    if (this != &rhs) {
        this->_state = rhs._state;
        this->_statusCode = rhs._statusCode;
        this->_rawBuffer = rhs._rawBuffer;
        
        this->_method = rhs._method;
        this->_uri = rhs._uri;
        this->_version = rhs._version;
        this->_headers = rhs._headers; 
        
        this->_body = rhs._body;
        this->_contentLength = rhs._contentLength;
        this->_bodyBytesRead = rhs._bodyBytesRead;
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

    if (_rawBuffer.length() > 16384) {
        _statusCode = 431;
        _state = STATE_ERROR;
    }
   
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
            if (_state == STATE_BODY && _rawBuffer.empty()) {
                processing = false; // We consumed all body bytes in the buffer, wait for more
            } else if (_state != STATE_BODY && _rawBuffer.find("\r\n") == std::string::npos) {
                processing = false; // We don't have a full line, wait for more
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

    if (space1 == std::string::npos || space2 == std::string::npos) {
        _statusCode = 400;
        _state = STATE_ERROR;
        return ;
    }

    _method = line.substr(0, space1);
    _uri = line.substr(space1 + 1, space2 - space1 - 1);
    
    if (_uri.empty()) {
        _statusCode = 400;
        _state = STATE_ERROR;
        return;
    }

    _version = line.substr(space2 + 1, pos - space2 - 1);
    if (_version != "HTTP/1.1") {
        _statusCode = 505;
        _state = STATE_ERROR;
        return;
    }

    _rawBuffer.erase(0, pos + 2);
    _state = STATE_HEADERS;
}

void Request::parseHeaders() {
    size_t pos;

    while ((pos = _rawBuffer.find("\r\n")) != std::string::npos) {
        if (pos == 0) {
            _rawBuffer.erase(0, 2);

            std::string lengthStr = getHeader("Content-Length");
            if (!lengthStr.empty()) {
                _contentLength = std::atoi(lengthStr.c_str());
                _state = STATE_BODY;
            }
            
            else if (getHeader("Transfer-Encoding") == "chunked") {
                // TODO: chunking logic 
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
            size_t start = value.find_first_not_of(' ');

            if (start != std::string::npos){
                value = value.substr(start);
            }
            _headers[key] = value;
        }
    }
}

void Request::parseBody() {
    size_t bytesToRead = _contentLength - _bodyBytesRead;
    size_t bufferSize = _rawBuffer.length();

    if (bufferSize == 0) {
        return ;
    }

    size_t chunkToRead = (bufferSize < bytesToRead) ? bufferSize : bytesToRead;
    _body += _rawBuffer.substr(0, chunkToRead);
    _bodyBytesRead += chunkToRead;
    _rawBuffer.erase(0, chunkToRead);

    if (_bodyBytesRead >= _contentLength){
        _state = STATE_COMPLETE;
    }
}