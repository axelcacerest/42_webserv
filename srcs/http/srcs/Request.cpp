#include "Request.hpp"

#include <cstddef>
#include <cstdlib>

#include "HttpUtils.hpp"
#include "StatusCodes.hpp"
#include "http.hpp"
#include "macros.hpp"
#include "utils.hpp"

Request::Request()
    : _state(STATE_REQUEST_LINE),
      _statusCode(200),
      _contentLength(0),
      _bodyBytesRead(0),
      _chunkSize(0),
      _maxBodySize(DEFAULT_MAX_BODY_SIZE),
      _headerBytesRead(0) {}

Request::Request(const Request &src) {
    *this = src;
}

Request &Request::operator=(const Request &rhs) {
    if (this != &rhs) {
        this->_state      = rhs._state;
        this->_statusCode = rhs._statusCode;
        this->_rawBuffer  = rhs._rawBuffer;

        this->_method      = rhs._method;
        this->_uri         = rhs._uri;
        this->_path        = rhs._path;
        this->_queryString = rhs._queryString;
        this->_version     = rhs._version;
        this->_headers     = rhs._headers;

        this->_body            = rhs._body;
        this->_contentLength   = rhs._contentLength;
        this->_bodyBytesRead   = rhs._bodyBytesRead;
        this->_chunkSize       = rhs._chunkSize;
        this->_maxBodySize     = rhs._maxBodySize;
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

std::string Request::getVersion() const {
    return _version;
}

const std::string &Request::getBody() const {
    return _body;
}

std::string Request::getPath() const {
    return _path;
}

std::string Request::getQueryString() const {
    return _queryString;
}

std::string Request::getHeader(const std::string &key) const {
    std::string lowerKey = key;
    HttpUtils::toLowerStr(lowerKey);

    std::map<std::string, std::string>::const_iterator it =
        _headers.find(lowerKey);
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

void Request::validateHeaders(const Server *config) {
    if (config) {
        const Location *loc =
            config->matchLocation(PathUtils::extractPath(_uri));
        if (loc && loc->getLocMaxSize() > 0) {
            _maxBodySize = loc->getLocMaxSize();
        } else if (config->getMaxSize() > 0) {
            _maxBodySize = config->getMaxSize();
        }
    }
    if (_version == "HTTP/1.1" && getHeader("Host").empty()) {
        _statusCode = 400;
        _state      = STATE_ERROR;
        return;
    }
    std::string te = getHeader("Transfer-Encoding");
    std::string cl = getHeader("Content-Length");

    if (!te.empty() && !cl.empty()) {
        _statusCode = 400;
        _state      = STATE_ERROR;
        return;
    }
    if (!te.empty()) {
        HttpUtils::toLowerStr(te);
        if (te == "chunked") {
            _state = STATE_CHUNKED_SIZE;
        } else {
            _statusCode = STATUS_NOT_IMPLEMENTED;
            _state      = STATE_ERROR;
            return;
        }
    } else if (!cl.empty()) {
        if (!Utils::isNumber(cl) ||
            !Utils::safeStrToUnsignedLong(cl, _contentLength)) {
            _statusCode = 400;
            _state      = STATE_ERROR;
            return;
        }
        if (_maxBodySize > 0 && _contentLength > _maxBodySize) {
            _statusCode = 413;
            _state      = STATE_ERROR;
        } else {
            _state = (_contentLength == 0) ? STATE_COMPLETE : STATE_BODY;
            if (_state == STATE_BODY) {
                _body.reserve(_contentLength);
            }
        }
    } else {
        _state = STATE_COMPLETE;
    }
}

bool Request::processHeaderLine(const std::string &line) {
    size_t colonPos = line.find(':');
    if (colonPos == std::string::npos) {
        _statusCode = 400;
        _state      = STATE_ERROR;

        return false;
    }

    if (colonPos == 0) {
        _statusCode = 400;
        _state      = STATE_ERROR;

        return false;
    }

    std::string key = line.substr(0, colonPos);
    if (!key.empty() &&
        (key[key.length() - 1] == ' ' || key[key.length() - 1] == '\t')) {
        _statusCode = 400;
        _state      = STATE_ERROR;

        return false;
    }

    HttpUtils::toLowerStr(key);
    std::string value = line.substr(colonPos + 1);

    HttpUtils::trimStr(value);

    if (_headers.find(key) != _headers.end()) {
        if (key == "content-length" && _headers[key] != value) {
            _statusCode = 400;
            _state      = STATE_ERROR;
            return false;
        }

        if (key == "host") {
            _statusCode = 400;
            _state      = STATE_ERROR;
            return false;
        }

        _headers[key] += ", " + value;
    } else {
        _headers[key] = value;
    }

    return true;
}

void Request::feed(const std::string &chunk, const Server *config) {
    _rawBuffer += chunk;
    bool processing = true;

    while (processing && _state != STATE_COMPLETE && _state != STATE_ERROR) {
        switch (_state) {
            case STATE_REQUEST_LINE:
                parseRequestLine();
                break;
            case STATE_HEADERS:
                parseHeaders(config);
                break;
            case STATE_BODY:
                parseBody();
                break;
            case STATE_CHUNKED_SIZE:
                parseChunkedSize();
                break;
            case STATE_CHUNKED_DATA:
                parseChunkedData();
                break;
            default:
                processing = false;
                break;
        }

        if (_state != STATE_COMPLETE && _state != STATE_ERROR) {
            if (_state == STATE_BODY && _rawBuffer.empty()) {
                processing = false;
            } else if (_state == STATE_CHUNKED_DATA &&
                       _rawBuffer.length() < _chunkSize + 2) {
                processing = false;
            } else if ((_state == STATE_REQUEST_LINE ||
                        _state == STATE_HEADERS ||
                        _state == STATE_CHUNKED_SIZE) &&
                       _rawBuffer.find("\r\n") == std::string::npos) {
                processing = false;
            }
        }
    }
}

void Request::parseRequestLine() {
    size_t pos = _rawBuffer.find("\r\n");

    if (pos == 0) {
        _rawBuffer.erase(0, 2);
        return;
    }

    if (pos == std::string::npos) {
        if (_rawBuffer.length() > MAX_HEADER_SIZE) {
            _statusCode = 414;
            _state      = STATE_ERROR;
        }

        return;
    }

    if (pos > MAX_HEADER_SIZE) {
        _statusCode = 414;
        _state      = STATE_ERROR;

        return;
    }

    std::string line = _rawBuffer.substr(0, pos);
    _rawBuffer.erase(0, pos + 2);

    _headerBytesRead += line.length() + 2;
    if (_headerBytesRead > MAX_HEADER_SIZE) {
        _statusCode = 431;
        _state      = STATE_ERROR;

        return;
    }

    // RFC 1945 validate no extra CR or LF
    if (line.find('\r') != std::string::npos ||
        line.find('\n') != std::string::npos) {
        _statusCode = 400;
        _state      = STATE_ERROR;

        return;
    }

    size_t space1 = line.find(' ');
    size_t space2 = line.find(' ', space1 + 1);

    if (space1 == std::string::npos || space2 == std::string::npos) {
        _statusCode = 400;
        _state      = STATE_ERROR;

        return;
    }

    _method = line.substr(0, space1);
    _uri    = line.substr(space1 + 1, space2 - space1 - 1);

    if (_uri.find("http://") == 0 || _uri.find("https://") == 0) {
        size_t pathStart = _uri.find('/', _uri.find("://") + 3);
        if (pathStart != std::string::npos) {
            _uri = _uri.substr(pathStart);
        } else {
            _uri = '/';
        }
    }

    if (_uri.empty()) {
        _statusCode = 400;
        _state      = STATE_ERROR;

        return;
    }

    size_t      queryPos = _uri.find('?');
    std::string rawPath;

    if (queryPos != std::string::npos) {
        rawPath      = _uri.substr(0, queryPos);
        _queryString = _uri.substr(queryPos + 1);
    } else {
        rawPath      = _uri;
        _queryString = "";
    }

    if (_method == "OPTIONS" && rawPath == "*") {
        _path = "*";
    } else {
        std::string decodedPath = decodePercent(rawPath);
        if (decodedPath.empty()) {
            _statusCode = 400;
            _state      = STATE_ERROR;

            return;
        }

        _path = normalizePath(decodedPath);
        if (_path.empty()) {
            _statusCode = 403;
            _state      = STATE_ERROR;

            return;
        }
    }

    _version = line.substr(space2 + 1);
    // check if the version is supported by the server
    if (_version != "HTTP/1.0" && _version != "HTTP/1.1") {
        // check if the invalid version of the request is not malformed
        bool wellFormed = isWellFormedHttpVersion(_version);
        if (wellFormed) {
            _statusCode = STATUS_HTTP_VERSION_NOT_SUPPORTED;
        } else {
            // if is malformed
            _statusCode = STATUS_BAD_REQUEST;
        }
        _state = STATE_ERROR;

        return;
    }

    _state = STATE_HEADERS;
}

void Request::parseHeaders(const Server *config) {
    if (_rawBuffer.find("\r\n") == std::string::npos) {
        if (_rawBuffer.length() > MAX_HEADER_SIZE) {
            _statusCode = 431;
            _state      = STATE_ERROR;
        }

        return;
    }

    size_t pos;
    while ((pos = _rawBuffer.find("\r\n")) != std::string::npos) {
        if (pos > MAX_HEADER_SIZE) {
            _statusCode = 431;
            _state      = STATE_ERROR;

            return;
        }

        if (pos == 0) {
            _rawBuffer.erase(0, 2);
            validateHeaders(config);

            return;
        }

        std::string line = _rawBuffer.substr(0, pos);
        _rawBuffer.erase(0, pos + 2);

        _headerBytesRead += line.length() + 2;
        if (_headerBytesRead > MAX_HEADER_SIZE) {
            _statusCode = 431;
            _state      = STATE_ERROR;

            return;
        }

        if (!processHeaderLine(line)) {
            return;
        }
    }
}

void Request::parseBody() {
    size_t bytesToRead = _contentLength - _bodyBytesRead;
    size_t bufferSize  = _rawBuffer.length();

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
            _state      = STATE_ERROR;
        }

        return;
    }

    if (pos > 1024) {
        _statusCode = 400;
        _state      = STATE_ERROR;

        return;
    }

    std::string hexStr = _rawBuffer.substr(0, pos);
    _rawBuffer.erase(0, pos + 2);

    size_t semiColonPos = hexStr.find(';');
    if (semiColonPos != std::string::npos) {
        hexStr = hexStr.substr(0, semiColonPos);
    }

    HttpUtils::trimStr(hexStr);

    if (hexStr.empty()) {
        _statusCode = 400;
        _state      = STATE_ERROR;

        return;
    }

    unsigned long chunk_size = 0;
    if (!Utils::isHexNumber(hexStr) ||
        !Utils::safeStrToUnsignedLong(hexStr, chunk_size, 16)) {
        _statusCode = 400;
        _state      = STATE_ERROR;
        return;
    }
    _chunkSize = chunk_size;

    if (_maxBodySize > 0 && _body.length() + _chunkSize > _maxBodySize) {
        _statusCode = 413;
        _state      = STATE_ERROR;

        return;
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
        _state      = STATE_ERROR;

        return;
    }

    _body += _rawBuffer.substr(0, _chunkSize);
    _rawBuffer.erase(0, _chunkSize + 2);
    _state = STATE_CHUNKED_SIZE;
}

bool Request::isWellFormedHttpVersion(const std::string &version) const {
    if (version.size() != 8) return false;

    if (version.compare(0, 5, "HTTP/") != 0) return false;

    if (version[6] != '.') return false;

    char major = version[5];
    char minor = version[7];

    if ((major < '0' || major > '9') || (minor < '0' || minor > '9'))
        return false;

    return true;
}

void Request::reset() {
    _state           = STATE_REQUEST_LINE;
    _statusCode      = 200;
    _contentLength   = 0;
    _bodyBytesRead   = 0;
    _chunkSize       = 0;
    _headerBytesRead = 0;

    _method.clear();
    _uri.clear();
    _path.clear();
    _queryString.clear();
    _version.clear();
    _headers.clear();
    std::string().swap(_body);
    std::string(_rawBuffer).swap(_rawBuffer);
}

void Request::dropBody() {
    std::string().swap(_body);
}

std::string Request::getCookie(const std::string &key) const {
    std::string header = getHeader("Cookie");
    size_t      pos    = 0;

    while (pos < header.length()) {
        size_t end = header.find(';', pos);
        if (end == std::string::npos) end = header.length();

        std::string pair = header.substr(pos, end - pos);
        HttpUtils::trimStr(pair);

        size_t eq = pair.find('=');
        if (eq != std::string::npos && pair.substr(0, eq) == key) {
            return pair.substr(eq + 1);
        }

        pos = end + 1;
    }

    return "";
}

void Request::setHeader(const std::string &key, const std::string &value) {
    _headers[key] = value;
}
