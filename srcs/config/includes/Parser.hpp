#ifndef PARSER_HPP
#define PARSER_HPP

#include "Token.hpp"
#include "Tokenizer.hpp"
#include "Location.hpp"
#include "Server.hpp"

#include <vector>
#include <iostream>
#include <cstring>
#include <fstream>
#include <sstream>

class   Parser
{
        private:
                std::vector<Server> _servers;
                int     _current;
                //MORE STUFF GOES HERE, I GUESS
        public:
                Parser();
                //Parser(const Parser &copy);
                //Parser &operator=(const Parser &copy);
                ~Parser();
};

#endif
