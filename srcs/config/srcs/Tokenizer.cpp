#include "../includes/webserv.hpp"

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

void  Tokenizer::tokenizeWords(int *pos)
{
  //FOR WORD TOKENIZATION. TEST EXTENSIVELY.
  int start = *pos;
  
  while (_saved_file[*pos])
  {
    if (std::isspace(_saved_file[*pos]) || _saved_file[*pos] == ';'
        || _saved_file[*pos] == '{' || _saved_file[*pos] == '}')
      break ;
    else
      (*pos)++;
  }
  _tokens.push_back(Token(_saved_file.substr(start, *pos - start), Token::WORD));
}

void  Tokenizer::tokenize(void)
{
  //TO TRAVERSE VECTOR LISTS, LIKELY USE ITERATORS, THEN TOKENS.SIZE()
  //RETURNS SIZE OF VECTOR, 0 IF EMPTY. TOKENS.CLEAR() EMPTIES THE VECTOR.
  int pos = 0;

  //CODE CAN LIKELY BE SIMPLIFIED, LOOK CLEANER, CHECK/RECHECK/ETC.
  //MIGHT MODIFY IT TO SKIP COMMENTS, BUT NOT TOO SURE HOW.
  while (_saved_file[pos])
  {
    while (std::isspace(_saved_file[pos]) && _saved_file[pos])
      pos++;
    if (_saved_file[pos] == '\0')
      break ;
    else if (_saved_file[pos] == '{')
    {
      //NEED TO KNOW IM PASSING THIS PROPERLY.
      _tokens.push_back(Token("{", Token::BRACKET_R));
      pos++;
    }
    else if (_saved_file[pos] == '}')
    {
      _tokens.push_back(Token("}", Token::BRACKET_L));
      pos++;
    }
    else if (_saved_file[pos] == ';')
    {
      _tokens.push_back(Token(";", Token::SCOLON));
      pos++;
    }
    else
      tokenizeWords(&pos);
  }
}

Tokenizer  Tokenizer::tokenizeFile(std::ifstream &open_file)
{
  //THIS SAVES THE FILE INTO A STRING AND LATER TOKENIZES ITS CONTENTS.
  //A VECTOR OF TOKENS GOES INSIDE OF THE TOKENIZER OBJECT, EACH TOKEN BEING AN OBJECT.
  //THEN WE RETURN SAID TOKENIZER, WHICH WILL BE USED TO CREATE THE SERVERS LATER.
  std::string saved_file;

  saved_file = fileReading(open_file);
  if (saved_file.empty())
    throw ConfigException("Error reading file");
  Tokenizer tokenizer(saved_file);
  tokenizer.tokenize();
  tokenizer.printTokens();
  //DO I HAVE TO DO SOMETHING ELSE HERE, OR JUST RETURN AFTER TOKENIZATION?
  return (tokenizer);
}

void  Tokenizer::printTokens(void)
{
   for (std::vector<Token>::const_iterator it = _tokens.begin();
         it != _tokens.end(); ++it)
    {
        std::cout << "Token: ["
                  << it->getValue()
                  << "] Type: "
                  << it->getType()
                  << std::endl;
    }
}
