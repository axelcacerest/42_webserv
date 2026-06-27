#include "../includes/ConfigException.hpp"

ConfigException::ConfigException()
{
}

ConfigException::ConfigException(std::string message)
{
  _message = message;
}

ConfigException::ConfigException(const ConfigException &copy)
{
  *this = copy;
}

ConfigException  &ConfigException::operator=(const ConfigException &copy)
{
  if (this != &copy)
    this->_message = copy._message;
  return (*this);
}

ConfigException::~ConfigException() throw()
{
  //LIKELY FREE THINGS OR SOMETHING.
}

const char* ConfigException::what() const throw()
{
  return _message.c_str();
}
