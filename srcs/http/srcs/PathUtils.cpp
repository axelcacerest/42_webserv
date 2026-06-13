#include "../includes/http.hpp"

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
        }
		
		else {
            if (i + 2 >= encoded.length()) {
                return "";
            }
            char hex1 = encoded[i + 1];
            char hex2 = encoded[i + 2];
   
			if (std::isxdigit(hex1) && std::isxdigit(hex2)) {
                char decodedChar = static_cast<char>((hexCharToInt(hex1) * 16) + hexCharToInt(hex2));
				if (decodedChar == '\0')
					return "";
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
    size_t start = 0;
    size_t end = 0;

    // 1. going over the string looking for delimiter '/'
    while ((end = path.find('/', start)) != std::string::npos) {
        std::string token = path.substr(start, end - start);
        start = end + 1;

        if (token.empty() || token == ".") {
            continue; // ignoring "//" and dots "."
        } else if (token == "..") {
            if (!stack.empty()) {
                stack.pop_back();
            }
        } else {
            return ""; // reject traversal above root,
        }
		stack.push_back(token);
    }
    
    // 3. process the last token after last slash
    std::string lastToken = path.substr(start);
    if (!lastToken.empty() && lastToken != ".") {
        if (lastToken == "..") {
            if (!stack.empty()) {
                stack.pop_back();
            } else {
				return "";
			}
        } else {
            stack.push_back(lastToken);
        }
    }
    // 4. rebuild the final route
    if (stack.empty()) {
        return "/";
    }
    std::string normalized = "";
    for (size_t i = 0; i < stack.size(); ++i) {
        normalized += "/" + stack[i];
    }
	// we must diferenciate over a directory request and a file reques
	// if it's a directory, we should add the '/' in the end of the path.
    if (path.length() > 1 && path[path.length() - 1] == '/' && normalized != "/") {
        normalized += "/";
    }
	return normalized;
}
