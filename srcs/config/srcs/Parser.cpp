#include "../includes/Parser.hpp"

Parser::Parser()
{
  //IM ASSUMING EMPTY
}

/*Parser::Parser(const Parser &copy)
{
  *this = copy;
}*/

/*Parser  &Parser::operator=(const Parser &copy)
{
  if (this != &copy)
    this->_open_file = &copy._open_file;
  return (*this);
}*/

Parser::~Parser()
{
  //LIKELY FREE THINGS OR SOMETHING.
}

void  Parser::setTokenizer(std::ifstream &open_file)
{
  _tokenizer = _tokenizer.tokenizeFile(open_file);
}
