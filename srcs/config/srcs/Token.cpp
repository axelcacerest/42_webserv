#include "../includes/Token.hpp"

Token::Token(): _value("")
{
}

Token::Token(std::string val, Type typ)
{
  //ADD _POS AND _LINE IMPLEMENTATION IF I END UP ADDING THEM.
  _value = val;
  _type = typ;
}

Token::Token(const Token &copy)
{
  *this = copy;
}

//MAKE SURE THE COPY CONSTRUCTOR IS FULLY FUNCTIONAL.

Token  &Token::operator=(const Token &copy)
{
  if (this != &copy)
  {
    this->_value = copy._value;
    this->_type = copy._type;
  }
  return (*this);
}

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
