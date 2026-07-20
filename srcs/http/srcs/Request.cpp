#include "Request.hpp"
#include <cstddef>
#include <cstdlib>
#include "http.hpp"

static void toLowerStr(std::string& str) {
    for (size_t i = 0; i < str.length(); ++i) {
        str[i] = std::tolower(str[i]);
    }
}

static void trimStr(std::string& str) {
    size_t start = str.find_first_not_of(" \t");
    if (start == std::string::npos) {
        str.clear();
        return;
    }
    size_t end = str.find_last_not_of(" \t");
    str = str.substr(start, end - start + 1);
}

Request::Request() 
    : _state(STATE_REQUEST_LINE), 
      _statusCode(200), 
      _contentLength(0), 
      _bodyBytesRead(0),
      _chunkSize(0),
      _maxBodySize(1048576),
	  _headerBytesRead(0) {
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
        this->_path = rhs._path;
        this->_queryString = rhs._queryString;
        this->_version = rhs._version;
        this->_headers = rhs._headers; 
        
        this->_body = rhs._body;
        this->_contentLength = rhs._contentLength;
        this->_bodyBytesRead = rhs._bodyBytesRead;
        this->_chunkSize = rhs._chunkSize;
        this->_maxBodySize = rhs._maxBodySize;
		this->_headerBytesRead = rhs._headerBytesRead;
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

std::string Request::getBody() const {
    return _body;
}

std::string Request::getPath() const {
    return _path;
}

std::string Request::getQueryString() const {
    return _queryString;
}

std::string Request::getHeader(const std::string& key) const {
    std::string lowerKey = key;
    toLowerStr(lowerKey);
    
    std::map<std::string, std::string>::const_iterator it = _headers.find(lowerKey);
    return (it != _headers.end()) ? it->second : "";
}

std::map<std::string, std::string> Request::getHeaders() const {
    return _headers;
}

size_t Request::getMaxBodySize() const {
    return _maxBodySize;
}

void Request::setMaxBodySize(size_t size) {
    _maxBodySize = size;
}

void Request::feed(const std::string& chunk, const Server* config) {
    _rawBuffer += chunk;
    bool processing = true;
   
    while (processing && _state != STATE_COMPLETE && _state != STATE_ERROR) {
        switch (_state) {
            case STATE_REQUEST_LINE: parseRequestLine(); break;
            case STATE_HEADERS:      parseHeaders(config);     break;
            case STATE_BODY:         parseBody();        break;
            case STATE_CHUNKED_SIZE: parseChunkedSize(); break;
            case STATE_CHUNKED_DATA: parseChunkedData(); break;
            default:                 processing = false; break;
        }
        
        if (_state != STATE_COMPLETE && _state != STATE_ERROR) {
            if (_state == STATE_BODY && _rawBuffer.empty()) {
                processing = false;
            } else if (_state == STATE_CHUNKED_DATA && _rawBuffer.length() < _chunkSize + 2) {
                processing = false;
            } else if ((_state == STATE_REQUEST_LINE || _state == STATE_HEADERS || _state == STATE_CHUNKED_SIZE) && _rawBuffer.find("\r\n") == std::string::npos) {
                processing = false;
            }
        }
    _rawBuffer.clear();
    }
}

void Request::parseRequestLine() {
    size_t pos = _rawBuffer.find("\r\n");
    
    if (pos == 0) {
        _rawBuffer.erase(0, 2);
        return;
    }

    if (pos == std::string::npos) {
        if (_rawBuffer.length() > 8192) {
            _statusCode = 414;
            _state = STATE_ERROR;
        }
        return;
    }

    if (pos > 8192) {
        _statusCode = 414; 
        _state = STATE_ERROR;
        return;
    }
    
    std::string line = _rawBuffer.substr(0, pos);
    _rawBuffer.erase(0, pos + 2);
    
	_headerBytesRead += line.length() + 2;
	if (_headerBytesRead > 8192) {
		_statusCode = 431;
		_state = STATE_ERROR;
		return ;
	}

    size_t space1 = line.find(' ');
    size_t space2 = line.find(' ', space1 + 1);

    if (space1 == std::string::npos || space2 == std::string::npos) {
        _statusCode = 400;
        _state = STATE_ERROR;
        return;
    }

    _method = line.substr(0, space1);
    _uri = line.substr(space1 + 1, space2 - space1 - 1);
    
    if (_uri.empty()) {
        _statusCode = 400;
        _state = STATE_ERROR;
        return;
    }

    size_t queryPos = _uri.find('?');
    std::string rawPath;

    if (queryPos != std::string::npos) {
        rawPath = _uri.substr(0, queryPos);
        _queryString = _uri.substr(queryPos + 1);
    } else {
        rawPath = _uri;
        _queryString = "";
    }

    if (_method == "OPTIONS" && rawPath == "*") {
        _path = "*";
    } else {
        std::string decodedPath = decodePercent(rawPath);
        if (decodedPath.empty()) { 
            _statusCode = 400; 
            _state = STATE_ERROR;
            return;
        }

        _path = normalizePath(decodedPath);
        if (_path.empty()) {
            _statusCode = 403;
            _state = STATE_ERROR;
            return;
        }
    }

    _version = line.substr(space2 + 1);
    if (_version != "HTTP/1.1") {
        _statusCode = 505;
        _state = STATE_ERROR;
        return;
    }

    _state = STATE_HEADERS;
}

void Request::parseHeaders(const Server* config) {
    if (_rawBuffer.find("\r\n") == std::string::npos) {
        if (_rawBuffer.length() > 8192) {
            _statusCode = 431;
            _state = STATE_ERROR;
        }
        return;
    }

    size_t pos;
    while ((pos = _rawBuffer.find("\r\n")) != std::string::npos) {
        if (pos > 8192) {
            _statusCode = 431;
            _state = STATE_ERROR;
            return;
        }

        if (pos == 0) {
            _rawBuffer.erase(0, 2);

			if (config != NULL) {
				const Location* loc = config->matchLocation(_uri);
				if (loc != NULL) {
					_maxBodySize = loc->getLocMaxSize();
				}
			}

			if (_version == "HTTP/1.1" && getHeader("Host").empty()) {
				_statusCode = 400;
				_state = STATE_ERROR;
				return ;
			}

            std::string te = getHeader("Transfer-Encoding");
            std::string cl = getHeader("Content-Length");

            if (!te.empty() && !cl.empty()) {
                _statusCode = 400; 
                _state = STATE_ERROR;
                return;
            }

            if (te == "chunked") {
                _state = STATE_CHUNKED_SIZE;
            } else if (!cl.empty()) {
				for (size_t i = 0; i < cl.length(); ++i) {
					if (!std::isdigit(cl[i])) {
						_statusCode = 400;
						_state = STATE_ERROR;
						return ;
					}
				}
                _contentLength = std::strtoul(cl.c_str(), NULL, 10);

                if (_contentLength > _maxBodySize) {
                    _statusCode = 413;
                    _state = STATE_ERROR;
                } else {
                    _state = (_contentLength == 0) ? STATE_COMPLETE : STATE_BODY;
                }
            } else {
                _state = STATE_COMPLETE;
            }
            return;
        }

        std::string line = _rawBuffer.substr(0, pos);
        _rawBuffer.erase(0, pos + 2);
        
		_headerBytesRead += line.length() + 2;
		if (_headerBytesRead > 8192) {
			_statusCode = 431;
			_state = STATE_ERROR;
			return ;
		}
        size_t colonPos = line.find(':');
        if (colonPos == std::string::npos) {
            _statusCode = 400;
            _state = STATE_ERROR;
            return;
        }

        std::string key = line.substr(0, colonPos);
        if (!key.empty() && (key[key.length() - 1] == ' ' || key[key.length() - 1] == '\t')) {
            _statusCode = 400;
            _state = STATE_ERROR;
            return;
        }

        toLowerStr(key);

        std::string value = line.substr(colonPos + 1);
        trimStr(value);

        if (_headers.find(key) != _headers.end()) {
            if (key == "content-length" && _headers[key] != value) {
                _statusCode = 400;
                _state = STATE_ERROR;
                return;
            }
            _headers[key] += ", " + value;
        } else {
            _headers[key] = value;
        }
    }
}

void Request::parseBody() {
    size_t bytesToRead = _contentLength - _bodyBytesRead;
    size_t bufferSize = _rawBuffer.length();

    if (bufferSize == 0) return;

    size_t chunkToRead = (bufferSize < bytesToRead) ? bufferSize : bytesToRead;
    _body += _rawBuffer.substr(0, chunkToRead);
    _bodyBytesRead += chunkToRead;
    _rawBuffer.erase(0, chunkToRead);

    if (_bodyBytesRead >= _contentLength) {
        _state = STATE_COMPLETE;
    }
}

void Request::parseChunkedSize() {
    size_t pos = _rawBuffer.find("\r\n");
    
    if (pos == std::string::npos) {
        if (_rawBuffer.length() > 1024) {
            _statusCode = 400; 
            _state = STATE_ERROR;
        }
        return;
    }

    if (pos > 1024) {
        _statusCode = 400;
        _state = STATE_ERROR;
        return;
    }

    std::string hexStr = _rawBuffer.substr(0, pos);
    _rawBuffer.erase(0, pos + 2);

    size_t semiColonPos = hexStr.find(';');
    if (semiColonPos != std::string::npos) {
        hexStr = hexStr.substr(0, semiColonPos);
    }

    trimStr(hexStr); 

    if (hexStr.empty()) {
        _statusCode = 400;
        _state = STATE_ERROR;
        return;
    }
    
    for (size_t i = 0; i < hexStr.length(); ++i) {
        if (!std::isxdigit(hexStr[i])) {
            _statusCode = 400;
            _state = STATE_ERROR;
            return;
        }
    }

    _chunkSize = std::strtol(hexStr.c_str(), NULL, 16);

    if (_body.length() + _chunkSize > _maxBodySize) {
        _statusCode = 413;
        _state = STATE_ERROR;
		return ;
    }

    if (_chunkSize == 0) {
        _contentLength = _body.length();
		if (_rawBuffer.length() >= 2 && _rawBuffer.substr(0, 2) == "\r\n") {
			_rawBuffer.erase(0, 2);
		}
        _state = STATE_COMPLETE;
    } else {
        _state = STATE_CHUNKED_DATA;
    }
}

void Request::parseChunkedData() {
    if (_rawBuffer.length() < _chunkSize + 2) return;

    if (_rawBuffer.substr(_chunkSize, 2) != "\r\n") {
        _statusCode = 400; 
        _state = STATE_ERROR;
        return;
    }

    _body += _rawBuffer.substr(0, _chunkSize);
    _rawBuffer.erase(0, _chunkSize + 2);
    _state = STATE_CHUNKED_SIZE;
}

void Request::reset() {
    _state = STATE_REQUEST_LINE;
    _statusCode = 200;
    _contentLength = 0;
    _bodyBytesRead = 0;
    _chunkSize = 0;
	_headerBytesRead = 0;
    
    _method.clear();
    _uri.clear();
    _path.clear();
    _queryString.clear();
    _version.clear();
    _headers.clear();
    _body.clear();
}
