#ifndef WEBSERV_HPP
#define WEBSERV_HPP

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <vector>

#include "ConfigException.hpp"
#include "Location.hpp"
#include "Parser.hpp"
#include "Server.hpp"
#include "Token.hpp"
#include "Tokenizer.hpp"
#include "macros.hpp"
#include "utils.hpp"

std::string fileReading(std::ifstream &open_file);

#endif
