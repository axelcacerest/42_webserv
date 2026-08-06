#include "HttpResponse.hpp"

#include <cctype>
#include <cstddef>
#include <fstream>
#include <map>
#include <ostream>
#include <sstream>

#include "MimeTypes.hpp"
#include "StatusCodes.hpp"

HttpResponse::HttpResponse()
    : _statusCode(STATUS_OK), _reasonPhrase("OK"), _version("HTTP/1.1") {}

HttpResponse::HttpResponse(const HttpResponse& src) {
    *this = src;
}

HttpResponse& HttpResponse::operator=(const HttpResponse& rhs) {
    if (this != &rhs) {
        this->_statusCode         = rhs._statusCode;
        this->_reasonPhrase       = rhs._reasonPhrase;
        this->_headers            = rhs._headers;
        this->_body               = rhs._body;
        this->_serialized         = rhs._serialized;
        this->_serialized_headers = rhs._serialized_headers;
        this->_version            = rhs._version;
        this->_setCookies         = rhs._setCookies;
    }

    return *this;
}

HttpResponse::~HttpResponse() {}

void HttpResponse::setStatus(int code) {
    _serialized_headers.clear();
    _serialized.clear();
    _statusCode   = code;
    _reasonPhrase = StatusCodes::reason(code);
}

void HttpResponse::setHeader(const std::string& key, const std::string& value) {
    _serialized_headers.clear();
    std::string lowerKey = key;

    HttpUtils::toLowerStr(lowerKey);
    _serialized.clear();
    _headers[lowerKey] = value;
}

void HttpResponse::addSetCookie(const std::string& cookie) {
    _serialized_headers.clear();
    _serialized.clear();

    _setCookies.push_back(cookie);
}

void HttpResponse::setBody(const std::string& body) {
    _serialized_headers.clear();
    _serialized.clear();
    _body = body;
}

bool HttpResponse::setBodyFromFile(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    std::stringstream ss;
    ss << file.rdbuf();
    _body = ss.str();
    file.close();
    HttpResponse::setHeader("Content-Type", MimeTypes::byExtension(path));
    _serialized.clear();

    return true;
}

std::string HttpResponse::getHeader(const std::string& key) const {
    std::string lowerKey = key;

    for (size_t i = 0; i < lowerKey.length(); i++) {
        lowerKey[i] = std::tolower(lowerKey[i]);
    }

    std::map<std::string, std::string>::const_iterator it =
        _headers.find(lowerKey);

    if (it != _headers.end()) {
        return it->second;
    }

    return "";
}

void HttpResponse::applyDefaultHeaders() {
    if (_statusCode / 100 != 1 && _statusCode != 204) {
        std::ostringstream cl;
        cl << _body.length();

        setHeader("Content-Length", cl.str());
        if (_headers.find("server") == _headers.end()) {
            setHeader("Server", "webserv/1.1");
        }

        if (_headers.find("connection") == _headers.end()) {
            setHeader("Connection", "keep-alive");
        }

        if (_headers.find("content-type") == _headers.end()) {
            setHeader("Content-type", "text/plain");
        }

        if (_headers.find("date") == _headers.end()) {
            char       dateBuffer[128];
            time_t     now     = time(NULL);
            struct tm* tm_info = gmtime(&now);
            strftime(dateBuffer, sizeof(dateBuffer),
                     "%a, %d %b %Y %H:%M:%S GMT", tm_info);
            setHeader("Date", dateBuffer);
        }
    }
}

std::string HttpResponse::emitHead() {
    std::ostringstream response;

    response << _version << " " << _statusCode << " " << _reasonPhrase
             << "\r\n";

    for (std::map<std::string, std::string>::const_iterator it =
             _headers.begin();
         it != _headers.end(); ++it) {
        std::string key     = it->first;
        bool        capNext = true;

        for (size_t i = 0; i < key.length(); i++) {
            if (capNext && std::isalpha(key[i])) {
                key[i]  = std::toupper(key[i]);
                capNext = false;
            } else if (key[i] == '-') {
                capNext = true;
            }
        }
        response << key << ": " << it->second << "\r\n";
    }

    for (size_t i = 0; i < _setCookies.size(); i++) {
        response << "Set-Cookie: " << _setCookies[i] << "\r\n";
    }

    response << "\r\n";

    return response.str();
}

const std::string& HttpResponse::serializeHeaders() {
    if (!_serialized_headers.empty()) {
        return _serialized_headers;
    }

    applyDefaultHeaders();
    _serialized_headers = emitHead();

    return _serialized_headers;
}

const std::string& HttpResponse::serialize() {
    if (!_serialized.empty()) {
        return _serialized;
    }

    applyDefaultHeaders();
    _serialized = emitHead();
    _serialized.reserve(_serialized.size() + _body.size());
    _serialized += _body;

    return _serialized;
}

void HttpResponse::release() {
    std::string().swap(_body);
    std::string().swap(_serialized);
    std::string().swap(_serialized_headers);
}

void HttpResponse::adoptBody(std::string& body) {
    _serialized_headers.clear();
    _serialized.clear();
    _body.swap(body);
}

void HttpResponse::takeSerialized(std::string& out) {
    serialize();
    out.swap(_serialized);
    std::string().swap(_body);
}
