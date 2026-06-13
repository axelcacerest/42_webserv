#ifndef HTTP_HPP
#define HTTP_HPP

#include <iostream>
#include <cctype>
#include <string>
#include <cstdlib>
#include <vector>

std::string decodePercent(const std::string& encoded);
std::string normalizePath(const std::string& path);

#endif
