#include "../includes/StatusCodes.hpp"

std::map<int, std::string> StatusCodes::_codes = StatusCodes::initCodes();

std::map<int, std::string> StatusCodes::initCodes() {
    std::map<int, std::string> codes;
    // 2xx Success
    codes[200] = "OK";
    codes[201] = "Created";
    codes[204] = "No Content";
    // 3xx Redirection
    codes[301] = "Moved Permanently";
    codes[302] = "Found";
    codes[304] = "Not Modified";
    // 4xx Client Error
    codes[400] = "Bad Request";
    codes[401] = "Unauthorized";
    codes[403] = "Forbidden";
    codes[404] = "Not Found";
    codes[405] = "Method Not Allowed";
    codes[413] = "Payload Too Large";
    codes[414] = "URI Too Long";
    codes[431] = "Request Header Fields Too Large";
    // 5xx Server Error
    codes[500] = "Internal Server Error";
    codes[501] = "Not Implemented";
    codes[505] = "HTTP Version Not Supported";
    codes[408] = "Request Timeout";
	codes[502] = "Bad Gateway";
	codes[503] = "Service Unavailable";
	codes[504] = "Gateway Timeout";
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
