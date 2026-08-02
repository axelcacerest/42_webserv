#include "../includes/webserv.hpp"
#include "Tokenizer.hpp"
#include <cstdlib>
#include <limits.h>

static std::string resolveRootAtParse(const std::string& path) {
	if (path.empty() || path[0] == '/')
		return path;

	char buffer[PATH_MAX];
	if (realpath(path.c_str(), buffer) != NULL) {
		return std::string(buffer);
	}

	return path;
}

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
}

void  Tokenizer::tokenizeWords(int *pos)
{
  int start = *pos;

  while (_saved_file[*pos])
  {
    if (std::isspace(_saved_file[*pos]) || _saved_file[*pos] == ';'
        || _saved_file[*pos] == '{' || _saved_file[*pos] == '}')
      break ;
    else
      (*pos)++;
  }
  _tokens.push_back(Token(_saved_file.substr(start, *pos - start)));
}

void  Tokenizer::tokenize(void)
{
  int pos = 0;

  while (_saved_file[pos])
  {
    while (std::isspace(_saved_file[pos]) && _saved_file[pos])
      pos++;
	if (_saved_file[pos] == '#') {
		while (_saved_file[pos] && _saved_file[pos] != '\n') {
			pos++;
		}
		if (_saved_file[pos] == '\n') {
			pos++;
		}
		continue ;
	}
    if (_saved_file[pos] == '\0')
      break ;
    else if (_saved_file[pos] == '{')
    {
      _tokens.push_back(Token("{"));
      pos++;
    }
    else if (_saved_file[pos] == '}')
    {
      _tokens.push_back(Token("}"));
      pos++;
    }
    else if (_saved_file[pos] == ';')
    {
      _tokens.push_back(Token(";"));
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
    throw ConfigException("Unexpected token found");
  _curr++;
}

void  Tokenizer::parseCGITimeout(Server &server)
{
  _curr++;
  server.setCGITimeout(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::parseIdleTimeout(Server &server)
{
  _curr++;
  server.setIdleTimeout(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::parseErrorPage(Server &server)
{
  std::string number;
  int error_code = 0;

  _curr++;
  number = current().getValue();
  if (!Utils::isNumber(number) || !Utils::safeStrToInt(number, error_code) || error_code < 100 || error_code > 599)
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
  server.setRootDir(resolveRootAtParse(current().getValue()));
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
	if (server.getListen() == 0)
		throw ConfigException("Missing listen directive in server block");
  server.setDefaultSize();
  server.setDefaultCGITimeout();
  server.setDefaultIdleTimeout();
}

void  Tokenizer::parseCgiExtensions(std::vector<std::string> &exts)
{
  _curr++;
  if (current().getValue() == ";" || current().getValue() == "{" || current().getValue() == "}")
    throw ConfigException("Unexpected token found");
  while (current().getValue() != ";")
  {
    if (current().getValue() == "{" || current().getValue() == "}")
      throw ConfigException("Unexpected token found");
    for (size_t i = 0; i < exts.size(); i++)
    {
      if (exts[i] == current().getValue())
        throw ConfigException("Duplicated CGI extension found");
    }
    if (current().getValue()[0] != '.' || current().getValue().size() <= 1)
      throw ConfigException("Invalid CGI extension found");
    exts.push_back(current().getValue());
    _curr++;
  }
  expect(";");
}

void  Tokenizer::parseCgiPaths(std::vector<std::string> &paths)
{
  _curr++;
  if (current().getValue() == ";" || current().getValue() == "{" || current().getValue() == "}")
    throw ConfigException("Unexpected token found");
  while (current().getValue() != ";")
  {
    if (current().getValue() == "{" || current().getValue() == "}")
      throw ConfigException("Unexpected token found");
    paths.push_back(current().getValue());
    _curr++;
  }
  expect(";");
}

void  Tokenizer::parseReturn(Location &location)
{
  std::string number;
  int ret_code = 0;

  _curr++;
  if (location.getReturnCode() != 0 || location.getReturnTarget() != "")
    throw ConfigException("Duplicated return directive");
  number = current().getValue();
    if (!Utils::isNumber(number) || !Utils::safeStrToInt(number, ret_code) ||
      (ret_code != 301 && ret_code != 302 && ret_code != 303 &&
       ret_code != 307 && ret_code != 308)) {
 	  	 throw ConfigException("Invalid return code (allowed: 301, 302, 303, 307, 308)");
	}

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
  if (!location.getMethods().empty())
    throw ConfigException("Duplicated methods directive");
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
  location.setLocRootDir(resolveRootAtParse(current().getValue()));
  _curr++;
  expect(";");
}

void  Tokenizer::parseLocPath(Location &location)
{
  location.setLocPath(current().getValue());
  _curr++;
}

void  Tokenizer::parseCGITimeout(Location &location)
{
  _curr++;
  location.setCGITimeout(current().getValue());
  _curr++;
  expect(";");
}

void  Tokenizer::setLocationValues(Location &location,
  std::vector<std::string> exts, std::vector<std::string> paths)
{
  location.setCgis(exts, paths);
  location.setDefaultCGITimeout();
}

Location  Tokenizer::parseLocations(void)
{
  Location  location;
  std::vector<std::string>  exts;
  std::vector<std::string>  paths;

  expect("location");
  parseLocPath(location);
  expect("{");
  while (_curr < _tokens.size() && current().getValue() != "}")
  {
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
	else if (current().getValue() == "session")
		parseSession(location);
    else if (current().getValue() == "upload_dir")
      parseUpload(location);
    else if (current().getValue() == "return")
      parseReturn(location);
    else if (current().getValue() == "cgi_extensions")
      parseCgiExtensions(exts);
    else if (current().getValue() == "cgi_paths")
      parseCgiPaths(paths);
    else if (current().getValue() == "cgi_timeout")
      parseCGITimeout(location);
    else
        throw ConfigException("Unexpected location value in config");
  }
  expect("}");
  setLocationValues(location, exts, paths);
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
      else if (current().getValue() == "idle_timeout")
        parseIdleTimeout(server);
      else if (current().getValue() == "cgi_timeout")
	parseCGITimeout(server);
      else
        throw ConfigException("Unexpected server value in config");
    }
    expect("}");
    setServerDefaults(server);
    servers.push_back(server);
  }

  for (size_t i = 0; i < servers.size(); ++i) {
    for (size_t j = i + 1; j < servers.size(); ++j) {
      if (servers[i].getListen() == servers[j].getListen() &&
          (servers[i].getHost() == servers[j].getHost() ||
           servers[i].getHost() == DEFAULT_HOST || servers[j].getHost() == DEFAULT_HOST)) {
        throw ConfigException("Duplicate listen host:port detected.");
      }
    }
  }

  return (servers);
}

void Tokenizer::parseSession(Location& location) {
	_curr++;

	location.setSessionEnabled(current().getValue());
	_curr++;
	expect(";");
}