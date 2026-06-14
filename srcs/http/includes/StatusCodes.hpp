#ifndef STATUS_CODES_HPP
#define STATUS_CODES_HPP

#include <string>
#include <map>

class StatusCodes {
private:
    static std::map<int, std::string> _codes;
    static std::map<int, std::string> initCodes();

public:
    static const std::string& reason(int code);
};

#endif
