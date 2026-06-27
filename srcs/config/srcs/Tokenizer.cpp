#include "../includes/webserv.hpp"

Tokenizer::Tokenizer()
{
}

Tokenizer::Tokenizer(std::string saved_file)
{
  _saved_file = saved_file;
  _curr = 0;
}

Tokenizer::Tokenizer(const Tokenizer &copy)
{
  *this = copy;
}

//MAKE SURE EVERYTHING WAS COPIED PROPERLY.

Tokenizer  &Tokenizer::operator=(const Tokenizer &copy)
{
  if (this != &copy)
  {
    this->_saved_file = copy._saved_file;
    this->_tokens = copy._tokens;
    this->_curr = copy._curr;
  }
  return (*this);
}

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
  //tokenizer.printTokens();
  //DO I HAVE TO DO SOMETHING ELSE HERE, OR JUST RETURN AFTER TOKENIZATION?
  return (tokenizer);
}

//LIKELY DELETE LATER, THIS FUNCTION JUST FOR TESTING.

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

Token &Tokenizer::current(void)
{
  if (_curr >= _tokens.size())
    throw ConfigException("Token index out of range");
  return (_tokens[_curr]);
}

void  Tokenizer::expect(std::string str)
{
  if (current().getValue() != str)
    throw ConfigException("Unexpected token found"); //LIKELY ADD THE VALUE OF THE TOKEN.
  _curr++;
}

void  Tokenizer::parseMaxSize(Server &server)
{
  _curr++;
  //VALID VALUE CHECKS GO HERE OR INSIDE SETTER?
  server.setMaxSize(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::parseName(Server &server)
{
  _curr++;
  //VALID VALUE CHECKS GO HERE OR INSIDE SETTER?
  server.setName(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::parseListen(Server &server)
{
  _curr++;
  //VALID VALUE CHECKS GO HERE OR INSIDE SETTER?
  server.setListen(current().getValue());
  _curr++;
  expect(";");
}

std::vector<Server> Tokenizer::parseServers(void)
{
  //I GUESS IF THE FIRST THING IN THE FILE ISN'T SERVER FOLLOWED BY A '{', RETURN ERROR.
  //THE FUNCTIONS THAT PARSE THE VALUES, ALSO CHECK THEIR VALIDITY, THIS MAKES IT SIMPLER.
  //
  //ONCE AN ENTIRE PROPER SERVER BLOCK HAS BEEN FOUND, USE SERVERS.PUSH_BACK AND ADD IT.
  //ONCE A LOCATION BLOCK IS FOUND, CALL THE LOCATION PARSING FUNCTION, IT TRIES TO
  //FIRST FIND A PATH /WHATEVER, AND THEN THE {, AFTER THAT IT CONTINUES THE SAME PROCESS
  //AS THE SERVER BLOCK FUNCTION, MAKE SURE TO CLARIFY WHICH DIRECTIVES ARE VALID FOR EACH.
  //THEN DO LOCATION.PUSH_BACK OF IT.
  std::vector<Server> servers;

  while (_curr < _tokens.size())
  {
    Server  server;
    expect("server");
    expect("{");
    while (_curr < _tokens.size() && current().getValue() != "}")
    {
      //PROPERLY PARSE LOCATIONS, CALL ANOTHER SIMILAR FUNCTION, AND PARSE ALL OTHER VALS.
      if (current().getValue() == "location")
        std::cout << "Location parsing not implemented yet " << _curr++ << std::endl;
      else if (current().getValue() == "listen")
        parseListen(server);
      else if (current().getValue() == "server_name")
        parseName(server);
      else if (current().getValue() == "client_max_body_size")
        parseMaxSize(server);
      else if (current().getValue() == "error_page")
        std::cout << "Error page parsing not implemented yet " << _curr++ << std::endl;
      else
        throw ConfigException("Unexpected value in config"); //LIKELY ADD VALUE TO EXCEPTION.
    }
    expect("}");
    servers.push_back(server);
  }
  return (servers);
}
