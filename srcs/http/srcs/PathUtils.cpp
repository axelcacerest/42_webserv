#include "http.hpp"

// try to implement this helper with stringstream to compare performance.
int hexCharToInt(char c) {
    if (std::isdigit(c)) {
        return c - '0';
    } else if (std::islower(c)) {
        return c - 'a' + 10;
    } else {
        return c - 'A' + 10;
    }
}

std::string decodePercent(const std::string& encoded) {
    std::string decoded;
    decoded.reserve(encoded.length());

    for (size_t i = 0; i < encoded.length(); i++) {
        if (encoded[i] != '%') {
            decoded += encoded[i];
        } else {
            if (i + 2 >= encoded.length()) {
                return "";
            }
            char hex1 = encoded[i + 1];
            char hex2 = encoded[i + 2];

            if (std::isxdigit(hex1) && std::isxdigit(hex2)) {
                char decodedChar = static_cast<char>((hexCharToInt(hex1) * 16) +
                                                     hexCharToInt(hex2));
                if (decodedChar == '\0') return "";
                decoded += decodedChar;
                i += 2;
            }

            else {
                return "";
            }
        }
    }
    return decoded;
}

std::string normalizePath(const std::string& path) {
    std::vector<std::string> stack;
    size_t                   start = 0;
    size_t                   end   = 0;

    // 1. Iterate over the string looking for the '/' delimiter
    while ((end = path.find('/', start)) != std::string::npos) {
        std::string token = path.substr(start, end - start);
        start             = end + 1;
        if (token.empty() || token == ".") {
            continue;  // Ignore double slashes "//" and dots "."
        } else if (token == "..") {
            if (!stack.empty()) {
                stack.pop_back();  // Go up one valid level
            } else {
                // Stack is empty and ".." arrived. Attempt to escape root
                // directory.
                return "";  // Reject request: Directory Traversal attempt
            }
        } else {
            // It is a valid directory or file name
            stack.push_back(token);
        }
    }
    // 2. Process the last token after the final slash
    std::string lastToken = path.substr(start);
    if (!lastToken.empty() && lastToken != ".") {
        if (lastToken == "..") {
            if (!stack.empty()) {
                stack.pop_back();
            } else {
                return "";  // Reject request: Directory Traversal attempt
            }
        } else {
            stack.push_back(lastToken);
        }
    }
    // 3. Rebuild the final path
    if (stack.empty()) {
        return "/";
    }
    std::string normalized = "";
    for (size_t i = 0; i < stack.size(); ++i) {
        normalized += "/" + stack[i];
    }
    // 4. Differentiate between a directory request and a file request
    // If it was a directory, we append the trailing slash.
    if (path.length() > 1 && path[path.length() - 1] == '/' &&
        normalized != "/") {
        normalized += "/";
    }

    return normalized;
}

namespace PathUtils {
std::string extractPath(const std::string& uri) {
    size_t pos = uri.find('?');
    if (pos != std::string::npos) {
        return uri.substr(0, pos);
    }
    return uri;
}
}  // namespace PathUtils