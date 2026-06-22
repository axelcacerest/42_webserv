#include "../includes/Token.hpp"

Token::Token()
{
  //IM ASSUMING EMPTY
}

Token::Token(std::string val, Type typ)
{
  _value = val;
  _type = typ;
}

/*Token::Token(const Token &copy)
{
  *this = copy;
}*/

/*Token  &Token::operator=(const Token &copy)
{
  if (this != &copy)
    this->_open_file = &copy._open_file;
  return (*this);
}*/

Token::~Token()
{
  //LIKELY FREE THINGS OR SOMETHING.
}

std::string  Token::getValue(void) const
{
  return (_value);
}

int Token::getType(void) const
{
  return (_type);
}
