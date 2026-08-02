#ifndef HTTP_UTILS_HPP
#define HTTP_UTILS_HPP

#include <string>

namespace HttpUtils {
    void toLowerStr(std::string& str);
    void trimStr(std::string& str);
    std::string escapeHtml(const std::string& str);
	std::string urlEncode(const std::string& s);
}

#endif
