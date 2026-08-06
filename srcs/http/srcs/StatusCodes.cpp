#include "StatusCodes.hpp"

std::map<int, std::string> StatusCodes::_codes = StatusCodes::initCodes();

std::map<int, std::string> StatusCodes::initCodes() {
    std::map<int, std::string> codes;
    // 2xx Success
    codes[STATUS_OK]         = "OK";
    codes[STATUS_CREATED]    = "Created";
    codes[STATUS_NO_CONTENT] = "No Content";
    // 3xx Redirection
    codes[STATUS_MOVED_PERMANENTLY]  = "Moved Permanently";
    codes[STATUS_FOUND]              = "Found";
    codes[STATUS_NOT_MODIFIED]       = "Not Modified";
    codes[STATUS_MULTIPLE_CHOICES]   = "Multiple Choices";
    codes[STATUS_SEE_OTHER]          = "See Other";
    codes[STATUS_NOT_MODIFIED]       = "Not Modified";
    codes[STATUS_USE_PROXY]          = "Use Proxy";
    codes[STATUS_TEMPORARY_REDIRECT] = "Temporary Redirect";
    codes[STATUS_PERMANENT_REDIRECT] = "Permanent Redirect";
    // 4xx Client Error
    codes[STATUS_BAD_REQUEST]        = "Bad Request";
    codes[STATUS_UNAUTHORIZED]       = "Unauthorized";
    codes[STATUS_FORBIDDEN]          = "Forbidden";
    codes[STATUS_NOT_FOUND]          = "Not Found";
    codes[STATUS_METHOD_NOT_ALLOWED] = "Method Not Allowed";
    codes[STATUS_REQUEST_TIMEOUT]    = "Request Timeout";
    codes[STATUS_LENGTH_REQUIRED]    = "Length Required";
    codes[STATUS_PAYLOAD_TOO_LARGE]  = "Payload Too Large";
    codes[STATUS_URI_TOO_LONG]       = "URI Too Long";
    codes[STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE] =
        "Request Header Fields Too Large";
    // 5xx Server Error
    codes[STATUS_INTERNAL_SERVER_ERROR]      = "Internal Server Error";
    codes[STATUS_NOT_IMPLEMENTED]            = "Not Implemented";
    codes[STATUS_HTTP_VERSION_NOT_SUPPORTED] = "HTTP Version Not Supported";
    codes[STATUS_BAD_GATEWAY]                = "Bad Gateway";
    codes[STATUS_SERVICE_UNAVAILABLE]        = "Service Unavailable";
    codes[STATUS_GATEWAY_TIMEOUT]            = "Gateway Timeout";
    return codes;
}

const std::string& StatusCodes::reason(int code) {
    std::map<int, std::string>::const_iterator it = _codes.find(code);
    if (it != _codes.end()) {
        return it->second;
    }

    static const std::string unknown = "Unknown";
    return unknown;
}
