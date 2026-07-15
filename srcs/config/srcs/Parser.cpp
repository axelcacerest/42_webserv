#include "../includes/Parser.hpp"

Parser::Parser(): _curr(0)
{
}

Parser::Parser(const Parser &copy)
{
  *this = copy;
}

//THIS COPY CONSTRUCTOR MIGHT HAVE A FEW ISSUES, MAKE SURE TOKENIZER
//IS COPIED PROPERLY, SERVERS WILL BE AN ARRAY, MAKE SURE EVERY VALUE GETS COPIED.

Parser  &Parser::operator=(const Parser &copy)
{
  if (this != &copy)
  {
    this->_servers = copy._servers;
    this->_tokenizer = copy._tokenizer;
    this->_curr = copy._curr;
  }
  return (*this);
}

Parser::~Parser()
{
  //LIKELY FREE THINGS OR SOMETHING.
}

void  Parser::setTokenizer(std::ifstream &open_file)
{
  _tokenizer = _tokenizer.tokenizeFile(open_file);
}

void  Parser::createServers(void)
{
  //DOES THIS RETURN ONLY ONE SERVER OR ALL OF THEM?
  _servers = _tokenizer.parseServers();
}

void  Parser::printDebug(void)
{
  for (size_t i = 0; i < _servers.size(); i++)
    _servers[i].print();
}

std::vector<Server>& Parser::getServers() {
	return _servers;
}