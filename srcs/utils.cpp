#include "../includes/utils.hpp"

#include <cctype>
#include <cstddef>
#include <sstream>

Utils::Utils() {}
Utils::~Utils() {}

std::string Utils::translateAddress(const struct sockaddr_in &peer_address) {
    unsigned long      host_address = ntohl(peer_address.sin_addr.s_addr);
    unsigned int       first_octet  = (host_address >> 24) & 0xff;
    unsigned int       second_octet = (host_address >> 16) & 0xff;
    unsigned int       third_octet  = (host_address >> 8) & 0xff;
    unsigned int       fourth_octet = host_address & 0xff;
    std::ostringstream result;

    result << first_octet << "." << second_octet << "." << third_octet << "."
           << fourth_octet;
    return result.str();
}

bool Utils::isNumber(const std::string &str) {
    if (str.empty()) return false;
    for (size_t i = 0; i < str.size(); ++i) {
        if (!std::isdigit(str[i])) return false;
    }
    return true;
}

bool Utils::isHexNumber(const std::string &str) {
    if (str.empty()) return false;
    for (size_t i = 0; i < str.size(); ++i) {
        if (!std::isxdigit(str[i])) return false;
    }
    return true;
}

bool Utils::safeStrToLong(const std::string &str, long &out_val, int base,
                          bool allow_trailing) {
    if (str.empty() || (base != 10 && base != 16)) return false;

    size_t i = 0;
    while (i < str.size() && std::isspace(str[i])) ++i;

    if (i == str.size()) return false;

    bool negative = false;
    if (str[i] == '-') {
        negative = true;
        ++i;
    } else if (str[i] == '+') {
        ++i;
    }

    if (base == 16 && i + 2 <= str.size() && str[i] == '0' &&
        (str[i + 1] == 'x' || str[i + 1] == 'X'))
        i += 2;

    size_t        start_digits = i;
    unsigned long val          = 0;
    unsigned long max_limit    = static_cast<unsigned long>(LONG_MAX);
    if (negative) max_limit = static_cast<unsigned long>(LONG_MAX) + 1UL;

    while (i < str.size()) {
        char c     = str[i];
        int  digit = -1;
        if (std::isdigit(c)) {
            digit = c - '0';
        } else if (base == 16 && std::isxdigit(c)) {
            c     = std::tolower(c);
            digit = 10 + (c - 'a');
        }

        if (digit == -1 || digit >= base) break;

        if (val > (max_limit - digit) / static_cast<unsigned long>(base))
            return false;

        val = val * static_cast<unsigned long>(base) +
              static_cast<unsigned long>(digit);
        ++i;
    }

    if (i == start_digits) return false;

    if (!allow_trailing) {
        while (i < str.size()) {
            if (!std::isspace(str[i])) return false;
            ++i;
        }
    }

    if (negative) {
        if (val == static_cast<unsigned long>(LONG_MAX) + 1UL)
            out_val = LONG_MIN;
        else
            out_val = -static_cast<long>(val);
    } else {
        out_val = static_cast<long>(val);
    }

    return true;
}

bool Utils::safeStrToInt(const std::string &str, int &out_val, int base,
                         bool allow_trailing) {
    long val;
    if (!safeStrToLong(str, val, base, allow_trailing)) return false;
    if (val < INT_MIN || val > INT_MAX) return false;
    out_val = static_cast<int>(val);
    return true;
}

bool Utils::safeStrToUnsignedLong(const std::string &str,
                                  unsigned long &out_val, int base,
                                  bool allow_trailing) {
    if (str.empty() || (base != 10 && base != 16)) return false;

    size_t i = 0;
    while (i < str.size() && std::isspace(str[i])) ++i;

    if (i == str.size()) return false;

    if (str[i] == '-') return false;
    if (str[i] == '+') ++i;

    if (base == 16 && i + 2 <= str.size() && str[i] == '0' &&
        (str[i + 1] == 'x' || str[i + 1] == 'X'))
        i += 2;

    size_t        start_digits = i;
    unsigned long val          = 0;

    while (i < str.size()) {
        char c     = str[i];
        int  digit = -1;
        if (std::isdigit(c)) {
            digit = c - '0';
        } else if (base == 16 && std::isxdigit(c)) {
            c     = std::tolower(c);
            digit = 10 + (c - 'a');
        }

        if (digit == -1 || digit >= base) break;

        if (val > (ULONG_MAX - static_cast<unsigned long>(digit)) /
                      static_cast<unsigned long>(base))
            return false;

        val = val * static_cast<unsigned long>(base) +
              static_cast<unsigned long>(digit);
        ++i;
    }

    if (i == start_digits) return false;

    if (!allow_trailing) {
        while (i < str.size()) {
            if (!std::isspace(str[i])) return false;
            ++i;
        }
    }

    out_val = val;
    return true;
}

bool Utils::parseSizeWithSuffix(const std::string &str, long &out_val) {
    if (str.empty()) return false;
    char        last = str[str.size() - 1];
    std::string number_str;
    long        multiplier = 1;

    if (last == 'K' || last == 'M' || last == 'G') {
        number_str = str.substr(0, str.size() - 1);
        if (last == 'K')
            multiplier = 1024;
        else if (last == 'M')
            multiplier = 1024 * 1024;
        else if (last == 'G')
            multiplier = 1024 * 1024 * 1024;
    } else if (std::isdigit(last)) {
        number_str = str;
        multiplier = 1;
    } else {
        return false;
    }

    if (!isNumber(number_str)) return false;

    long val;
    if (!safeStrToLong(number_str, val, 10) || val <= 0) return false;
    if (val > LONG_MAX / multiplier) return false;
    val = val * multiplier;
    if (val <= 0) return false;

    out_val = val;
    return true;
}
