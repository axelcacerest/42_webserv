#include "../includes/webserv.hpp"

Server::Server(): _listen(0), _host("0.0.0.0"), _root_dir(""), _max_size(0),
                  _index(""), _server_name("")
{
  //MAKE SURE TO CHECK WHAT SHOULD BE THE DEFAULT VALUES FOR EACH,
  //AND THEN INITIALIZE THE REST.
}

Server::Server(const Server &copy)
{
  *this = copy;
}

//SAME THING AS OTHERS, MAKE SURE EVERYTHING IS COPIED PROPERLY.

Server  &Server::operator=(const Server &copy)
{
  if (this != &copy)
  {
    this->_listen = copy._listen;
    this->_host = copy._host;
    this->_index = copy._index;
    this->_server_name = copy._server_name;
    this->_max_size = copy._max_size;
    this->_root_dir = copy._root_dir;
    this->_locations = copy._locations;
    this->_error_pages = copy._error_pages;
  }
  return (*this);
}

Server::~Server()
{
  //LIKELY FREE THINGS OR SOMETHING.
}

void  Server::setErrorPages(std::string value, int error_code)
{
  //DO ANY MORE CHECKS NEED TO BE DONE FOR THE ERROR PATH?
  if (_error_pages.find(error_code) != _error_pages.end())
    throw ConfigException("Duplicated error code");
  if (value == ";" || value == "{" || value == "}")
    throw ConfigException("Unexpected token found");
  _error_pages[error_code] = value;
}

std::map<int, std::string> Server::getErrorPages(void) const
{
  return (_error_pages);
}

std::string Server::getErrorPage(int error_code) const
{
  std::map<int, std::string>::const_iterator  it = _error_pages.find(error_code);

  if (it == _error_pages.end())
    return ("");
  return (it->second);
}

void  Server::setMaxSize(std::string value)
{
  //ADD MORE ERROR MESSAGES?
  if (_max_size != 0)
    throw ConfigException("Duplicated client_max_size directive");
  char  last = value[value.size() - 1];
  std::string number;

  if (last == 'K' || last == 'M' || last == 'G')
  {
    number = value.substr(0, value.size() - 1);
    if (!isNumber(number))
      throw ConfigException("Invalid client max size");
    _max_size = std::atol(number.c_str());
    if (_max_size <= 0)
      throw ConfigException("Invalid client max size");
    if (last == 'K')
      _max_size = _max_size * 1024;
    else if (last == 'M')
      _max_size = _max_size * 1024 * 1024;
    else if (last == 'G')
      _max_size = _max_size * 1024 * 1024 * 1024;
    return ;
  }
  else if (std::isdigit(last))
  {
    if (!isNumber(value))
      throw ConfigException("Invalid client max size");
    _max_size = std::atol(value.c_str());
    if (_max_size <= 0)
      throw ConfigException("Invalid client max size");
    return ;
  }
  else
    throw ConfigException("Invalid client max size");
}

long  Server::getMaxSize(void) const
{
  return (_max_size);
}

void  Server::setName(std::string value)
{
  if (_server_name != "")
    throw ConfigException("Duplicated server_name directive");
  if (value == ";" || value == "{" || value == "}")
    throw ConfigException("Unexpected token found");
  _server_name = value;
}

std::string Server::getName(void) const
{
  return (_server_name);
}

void  Server::setIndex(std::string value)
{
  if (_index != "")
    throw ConfigException("Duplicated index directive");
  if (value == ";" || value == "{" || value == "}")
    throw ConfigException("Unexpected token found");
  _index = value;
}

std::string Server::getIndex(void) const
{
  return (_index);
}

void  Server::setRootDir(std::string value)
{
  if (_root_dir != "")
    throw ConfigException("Duplicated root directive");
  if (value == ";" || value == "{" || value == "}")
    throw ConfigException("Unexpected token found");
  _root_dir = value;
}

std::string Server::getRootDir(void) const
{
  return (_root_dir);
}

void  Server::setListen(std::string value)
{
  std::string listen;
  int dots = 0;

  dots = value.rfind(':');
  if ((unsigned long)dots != std::string::npos)
  {
    if (_host != "0.0.0.0")
      throw ConfigException("Duplicated host directive");
    if (_listen != 0)
      throw ConfigException("Duplicated listen directive");
    _host = value.substr(0, dots);
    listen = value.substr(dots + 1);
    if (!isNumber(listen))
      throw ConfigException("Invalid listen port");
    _listen = std::atoi(listen.c_str());
    return ;
  }
  else
  {
    if (_listen != 0)
      throw ConfigException("Duplicated listen directive");
    if (!isNumber(value))
      throw ConfigException("Invalid listen port");
    _listen = std::atoi(value.c_str());
  }
}

std::string Server::getHost(void) const
{
  return (_host);
}

int Server::getListen(void) const
{
  return (_listen);
}

void  Server::setLocation(Location &location)
{
  //CHECK THAT THEY'RE ADDED PROPERLY TO THE VECTOR.
  _locations.push_back(location);
}

void  Server::setDefaultSize(void)
{
  if (_max_size == 0)
    _max_size = (1024 * 1024);
}

void  Server::printErrors(void)
{
  for (std::map<int, std::string>::const_iterator it = _error_pages.begin();
        it != _error_pages.end(); ++it)
  {
    std::cout << "Error code: " << it->first << " path is: " << it->second << std::endl;
  }
}

void  Server::print(void)
{
  std::cout << "Server name: " << _server_name << std::endl;
  std::cout << "Host: " << _host << std::endl;
  std::cout << "Listen: " << _listen << std::endl;
  std::cout << "Max size: " << _max_size << std::endl;
  std::cout << "Root dir: " << _root_dir << std::endl;
  std::cout << "Index: " << _index << std::endl;
  std::cout << "Printing error pages: " << std::endl;
  printErrors();
  for (size_t i = 0; i < _locations.size(); i++)
    _locations[i].print();
}

const std::vector<Location>& Server::getLocations() const {
	return _locations;
}

const Location* Server::matchLocation(const std::string& uri) const {
    const Location* best_match = NULL;
    size_t max_len = 0;
    for (size_t i = 0; i < _locations.size(); ++i) {
        std::string locPath = _locations[i].getLocPath();
        
        if (uri.find(locPath) == 0) {
            bool exactMatch = (uri.length() == locPath.length());
            bool trailingSlash = (locPath.length() > 0 && locPath[locPath.length() - 1] == '/');
            bool nextCharSlash = (uri.length() > locPath.length() && uri[locPath.length()] == '/');
            
            if (exactMatch || trailingSlash || nextCharSlash) {
                if (locPath.length() > max_len) {
                    max_len = locPath.length();
                    best_match = &_locations[i];
                }
            }
        }
    }
    return best_match;
}
