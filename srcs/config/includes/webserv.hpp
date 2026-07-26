#ifndef WEBSERV_HPP
#define WEBSERV_HPP

#include "macros.hpp"
#include "Token.hpp"
#include "Tokenizer.hpp"
#include "Location.hpp"
#include "Server.hpp"
#include "ConfigException.hpp"
#include "Parser.hpp"

#include <vector>
#include <map>
#include <iostream>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <sstream>

std::string fileReading(std::ifstream &open_file);
bool	isNumber(std::string &str);
void	checkFile(const std::string &file, std::ifstream &open_file);
void	runServer(int ac, char *av[]);

#endif
