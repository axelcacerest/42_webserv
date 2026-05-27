#include "../includes/Tokenizer.hpp"

Tokenizer::Tokenizer()
{
  //IM ASSUMING EMPTY
}

Tokenizer::Tokenizer(std::string saved_file)
{
  _saved_file = saved_file;
  _curr = 0;
}

/*Tokenizer::Tokenizer(const Tokenizer &copy)
{
  *this = copy;
}*/

/*Tokenizer  &Tokenizer::operator=(const Tokenizer &copy)
{
  if (this != &copy)
    this->_open_file = &copy._open_file;
  return (*this);
}*/

Tokenizer::~Tokenizer()
{
  //LIKELY FREE THINGS OR SOMETHING.
}

/*std::vector<Token>  tokenizer()
{
  //I HAVE TO SEE HOW I DECLARE/ADD/REMOVE/RETURN VALUES OF A VECTOR TYPE.

  return (tokens);
}*/
