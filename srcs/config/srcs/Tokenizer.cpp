#include "../includes/webserv.hpp"

Tokenizer::Tokenizer(): _saved_file(""), _curr(0)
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
  std::string saved_file;

  saved_file = fileReading(open_file);
  if (saved_file.empty())
    throw ConfigException("Error reading file");
  Tokenizer tokenizer(saved_file);
  tokenizer.tokenize();
  return (tokenizer);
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

void  Tokenizer::parseErrorPage(Server &server)
{
  //DUPLICATED ERROR CODES SHOULD BE REJECTED.
  std::string number;
  int error_code = 0;

  _curr++;
  number = current().getValue();
  if (!isNumber(number))
    throw ConfigException("Invalid error code");
  error_code = std::atoi(number.c_str());
  if (error_code < 100 || error_code > 599)
    throw ConfigException("Invalid error code");
  _curr++;
  server.setErrorPages(current().getValue(), error_code);
  _curr++;
  expect(";");
}

void  Tokenizer::parseMaxSize(Server &server)
{
  _curr++;
  server.setMaxSize(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::parseName(Server &server)
{
  _curr++;
  server.setName(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::parseIndex(Server &server)
{
  _curr++;
  server.setIndex(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::parseRootDir(Server &server)
{
  _curr++;
  server.setRootDir(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::parseListen(Server &server)
{
  _curr++;
  server.setListen(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::setServerDefaults(Server &server)
{
  server.setDefaultSize();
}

void  Tokenizer::parseCgi(Location &location)
{
  std::string extension;

  _curr++;
  if (current().getValue() == ";" || current().getValue() == "{" || current().getValue() == "}")
    throw ConfigException("Unexpected token found");
  extension = current().getValue();
  _curr++;
  location.setCgi(current().getValue(), extension);
  _curr++;
  expect(";");
}

void  Tokenizer::parseReturn(Location &location)
{
  std::string number;
  int ret_code = 0;

  _curr++;
  number = current().getValue();
  if (!isNumber(number))
    throw ConfigException("Invalid return code");
  ret_code = std::atoi(number.c_str());
  if (ret_code < 300 || ret_code > 400)
    throw ConfigException("Invalid return code");
  _curr++;
  location.setReturn(current().getValue(), ret_code);
  _curr++;
  expect(";");
}

void  Tokenizer::parseUpload(Location &location)
{
  _curr++;
  location.setUpload(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::parseAutoindex(Location &location)
{
  _curr++;
  location.setAutoindex(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::parseLocMaxSize(Location &location)
{
  _curr++;
  location.setLocMaxSize(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::parseMethods(Location &location)
{
  _curr++;
  if (current().getValue() == ";" || current().getValue() == "{" || current().getValue() == "}")
    throw ConfigException("Unexpected token found");
  while (_curr < _tokens.size() && current().getValue() != ";")
  {
    if (current().getValue() == "{" || current().getValue() == "}")
      throw ConfigException("Unexpected token found");
    location.setMethod(current().getValue());
    _curr++;
  }
  expect(";");
}

void  Tokenizer::parseLocIndex(Location &location)
{
  _curr++;
  location.setLocIndex(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::parseLocRootDir(Location &location)
{
  _curr++;
  location.setLocRootDir(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::parseLocPath(Location &location)
{
  //NO LOCATION SHOULD HAVE A REPEATED LOCATION PATH.
  //MAKE SURE NOTHING IS SKIPPED OR BROKEN.
  location.setLocPath(current().getValue());
  _curr++;
}

void  Tokenizer::setLocationDefaults(Location &location)
{
  location.setDefaultSize();
}

Location  Tokenizer::parseLocations(void)
{
  Location  location;

  expect("location");
  parseLocPath(location);
  expect("{");
  while (_curr < _tokens.size() && current().getValue() != "}")
  {
    //HERE WE CHECK EACH VALUE OF THE LOCATION AND CALL THE SETTERS.
    if (current().getValue() == "root")
      parseLocRootDir(location);
    else if (current().getValue() == "index")
      parseLocIndex(location);
    else if (current().getValue() == "methods")
      parseMethods(location);
    else if (current().getValue() == "client_max_body_size")
      parseLocMaxSize(location);
    else if (current().getValue() == "autoindex")
      parseAutoindex(location);
    else if (current().getValue() == "upload_dir")
      parseUpload(location);
    else if (current().getValue() == "return")
      parseReturn(location);
    else if (current().getValue() == "cgi_extension")
      parseCgi(location);
    else
        throw ConfigException("Unexpected location value in config"); //LIKELY ADD VALUE TO EXCEPTION.
  }
  expect("}");
  setLocationDefaults(location);
  return (location);
}

std::vector<Server> Tokenizer::parseServers(void)
{
  std::vector<Server> servers;

  while (_curr < _tokens.size())
  {
    Server  server;

    expect("server");
    expect("{");
    while (_curr < _tokens.size() && current().getValue() != "}")
    {
      if (current().getValue() == "location")
      {
        Location  location = parseLocations();
        server.setLocation(location);
      }
      else if (current().getValue() == "listen")
        parseListen(server);
      else if (current().getValue() == "root")
        parseRootDir(server);
      else if (current().getValue() == "index")
        parseIndex(server);
      else if (current().getValue() == "server_name")
        parseName(server);
      else if (current().getValue() == "client_max_body_size")
        parseMaxSize(server);
      else if (current().getValue() == "error_page")
        parseErrorPage(server);
      else
        throw ConfigException("Unexpected server value in config"); //LIKELY ADD VALUE TO EXCEPTION.
    }
    expect("}");
    setServerDefaults(server);
    servers.push_back(server);
  }
  return (servers);
}
