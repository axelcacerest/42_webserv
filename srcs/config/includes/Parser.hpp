#ifndef PARSER_HPP
#define PARSER_HPP

#include "Token.hpp"
#include "Tokenizer.hpp"
#include "Location.hpp"
#include "Server.hpp"
#include "ConfigException.hpp"

#include <vector>
#include <iostream>
#include <cstring>
#include <fstream>
#include <sstream>

//NOT SURE IF THIS IS THE BEST PLACE TO PUT THE VECTOR OF
//SERVERS, HOWEVER THAT'S WHAT I'LL DO FOR NOW.

class   Parser
{
        private:
                std::vector<Server> _servers;
                Tokenizer       _tokenizer;
                size_t          _curr; //THIS ONE CAN BE USED TO ITERATE THROUGH SERVERS.
                //MORE STUFF GOES HERE, I GUESS
        public:
                Parser();
                Parser(const Parser &copy);
                Parser &operator=(const Parser &copy);
                ~Parser();
                void    setTokenizer(std::ifstream &open_file);
                void    createServers(void);
                void    printDebug(void);
				std::vector<Server>& getServers(void);
};

#endif
