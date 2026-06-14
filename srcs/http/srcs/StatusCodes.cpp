#include "../includes/StatusCodes.hpp"

// Initialize the static map
std::map<int, std::string> StatusCodes::_codes = StatusCodes::initCodes();

std::map<int, std::string> StatusCodes::initCodes() {
    std::map<int, std::string> codes;
    codes[200] = "OK";
    codes[201] = "Created";
    codes[400] = "Bad Request";
    codes[404] = "Not Found";
    // TODO: Add all the other required codes here! (403, 405, 413, 500, etc.)
    return codes;
}

const std::string& StatusCodes::reason(int code) {
    std::map<int, std::string>::const_iterator it = _codes.find(code);
    if (it != _codes.end()) {
        return it->second;
    }
    
    // We need a static fallback string to return by const reference
    static const std::string unknown = "Unknown";
    return unknown;
}
