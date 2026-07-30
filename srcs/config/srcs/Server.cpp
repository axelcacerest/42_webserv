#include "../includes/webserv.hpp"

Server::Server(): _listen(0), _host(DEFAULT_HOST), _root_dir(""), _max_size(0),
                  _index(""), _server_name(""), _idle_timeout(0), _cgi_timeout(0)
{
}

Server::Server(const Server &copy)
{
  *this = copy;
}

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
    this->_idle_timeout = copy._idle_timeout;
    this->_cgi_timeout = copy._cgi_timeout;
  }
  return (*this);
}

Server::~Server()
{
}

void  Server::setErrorPages(std::string value, int error_code)
{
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

void  Server::setCGITimeout(std::string value)
{
  if (_cgi_timeout != 0)
    throw ConfigException("Duplicated cgi_timeout directive");
  if (!isNumber(value))
    throw ConfigException("Invalid cgi_timeout value");
  _cgi_timeout = std::atol(value.c_str());
  if (_cgi_timeout <= 0)
    throw ConfigException("Invalid cgi_timeout value");
}

long  Server::getCGITimeout(void) const
{
  return (_cgi_timeout);
}

void  Server::setIdleTimeout(std::string value)
{
  if (_idle_timeout != 0)
    throw ConfigException("Duplicated idle_timeout directive");
  if (!isNumber(value))
    throw ConfigException("Invalid idle_timeout value");
  _idle_timeout = std::atol(value.c_str());
  if (_idle_timeout <= 0)
    throw ConfigException("Invalid idle_timeout value");
}

long  Server::getIdleTimeout(void) const
{
  return (_idle_timeout);
}

void  Server::setMaxSize(std::string value)
{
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
    if (_max_size <= 0)
      throw ConfigException("Invalid client max size");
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
    if (_host != DEFAULT_HOST)
      throw ConfigException("Duplicated host directive");
    if (_listen != 0)
      throw ConfigException("Duplicated listen directive");
    _host = value.substr(0, dots);
    listen = value.substr(dots + 1);
    if (!isNumber(listen))
      throw ConfigException("Invalid listen port");
	long port = std::strtol(listen.c_str(), NULL, 10);
	if (port < 1 || port > 65535)
		throw ConfigException("Invalid listen port");
	_listen = port;
    return ;
  }
  else
  {
    if (_listen != 0)
      throw ConfigException("Duplicated listen directive");
    if (!isNumber(value))
      throw ConfigException("Invalid listen port");
    long port = std::strtol(listen.c_str(), NULL, 10);
	if (port < 1 || port > 65535) 
		throw ConfigException("Invalid listen port");
	_listen = port;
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
  for (size_t i = 0; i < _locations.size(); i++)
  {
    if (_locations[i].getLocPath() == location.getLocPath())
      throw ConfigException("Duplicated location paths");
  }
  _locations.push_back(location);
}

void  Server::setDefaultCGITimeout(void)
{
  if (_cgi_timeout == 0)
    _cgi_timeout = 5;
}

void  Server::setDefaultIdleTimeout(void)
{
  if (_idle_timeout == 0)
    _idle_timeout = 10;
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
  std::cout << "Idle timeout: " << _idle_timeout << std::endl;
  std::cout << "CGI timeout: " << _cgi_timeout << std::endl;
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
