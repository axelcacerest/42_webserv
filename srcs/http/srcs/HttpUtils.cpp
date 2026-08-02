#include "HttpUtils.hpp"
#include <cctype>

namespace HttpUtils {

    void toLowerStr(std::string& str) {
        for (size_t i = 0; i < str.length(); ++i) {
            str[i] = std::tolower(str[i]);
        }
    }

    void trimStr(std::string& str) {
        size_t start = str.find_first_not_of(" \t");
        if (start == std::string::npos) {
            str.clear();
            return;
        }
        size_t end = str.find_last_not_of(" \t");
        str = str.substr(start, end - start + 1);
    }

    std::string escapeHtml(const std::string& str) {
        std::string escaped;
        for (size_t i = 0; i < str.length(); ++i) {
            if (str[i] == '<') {
                escaped += "&lt;";
            } else if (str[i] == '>') {
                escaped += "&gt;";
            } else if (str[i] == '&') {
                escaped += "&amp;";
            } else if (str[i] == '"') {
                escaped += "&quot;";
            } else {
                escaped += str[i];
            }
        }
        return escaped;
    }
}


std::string HttpUtils::urlEncode(const std::string& s) {
	static const char *hex = "0123456789ABCDEF";
	std::string out;

	for (size_t i = 0; i < s.length(); ++i) {
		unsigned char c = static_cast<unsigned char>(s[i]);
		if (std::isalnum(c) || c == '-' || c == '.' || c == '_' || c == '~' || c == '/') {
			out += static_cast<char>(c);
		} else {
			out += '%';
			out += hex[c >> 4];
			out += hex[c & 0x0F];
		}
	}
	return out;
}