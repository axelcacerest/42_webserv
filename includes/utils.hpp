#ifndef UTILS_HPP
#define UTILS_HPP

#include <netinet/in.h>

#include <climits>
#include <string>

class Utils {
   private:
    Utils();
    Utils(const Utils &src);
    Utils &operator=(const Utils &rhs);
    ~Utils();

   public:
    static bool isNumber(const std::string &str);
    static bool isHexNumber(const std::string &str);
    static bool safeStrToLong(const std::string &str, long &out_val,
                              int base = 10, bool allow_trailing = false);
    static bool safeStrToInt(const std::string &str, int &out_val,
                             int base = 10, bool allow_trailing = false);
    static bool safeStrToUnsignedLong(const std::string &str,
                                      unsigned long &out_val, int base = 10,
                                      bool allow_trailing = false);
    static bool parseSizeWithSuffix(const std::string &str, long &out_val);
    static std::string translateAddress(const struct sockaddr_in &peer_address);
};

#endif
