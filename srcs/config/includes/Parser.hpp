#ifndef PARSER_HPP
#define PARSER_HPP

#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

#include "ConfigException.hpp"
#include "Location.hpp"
#include "Server.hpp"
#include "Token.hpp"
#include "Tokenizer.hpp"

class Parser {
   private:
    std::vector<Server> _servers;
    Tokenizer           _tokenizer;
    size_t              _curr;

   public:
    Parser();
    Parser(const Parser &copy);
    Parser &operator=(const Parser &copy);
    ~Parser();
    void                 setTokenizer(std::ifstream &open_file);
    void                 createServers(void);
    void                 printDebug(void);
    std::vector<Server> &getServers(void);
};

#endif
