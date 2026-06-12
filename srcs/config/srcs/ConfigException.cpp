#include "../includes/ConfigException.hpp"

ConfigException::ConfigException()
{
  //IM ASSUMING EMPTY
}

ConfigException::ConfigException(std::string message)
{
  _message = message;
}

/*ConfigException::ConfigException(const ConfigException &copy)
{
  *this = copy;
}*/

/*ConfigException  &ConfigException::operator=(const ConfigException &copy)
{
  if (this != &copy)
    this->_open_file = &copy._open_file;
  return (*this);
}*/

ConfigException::~ConfigException() throw()
{
  //LIKELY FREE THINGS OR SOMETHING.
}

const char* ConfigException::what() const throw()
{
  return _message.c_str();
}
