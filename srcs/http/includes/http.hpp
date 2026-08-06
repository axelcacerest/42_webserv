#ifndef HTTP_HPP
#define HTTP_HPP

#include <cctype>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

std::string decodePercent(const std::string& encoded);
std::string normalizePath(const std::string& path);

namespace PathUtils {
std::string extractPath(const std::string& uri);
}

#endif
