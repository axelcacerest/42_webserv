#ifndef CONFIGEXCEPTION_HPP
#define CONFIGEXCEPTION_HPP

#include <string>

class ConfigException : public std::exception {
   private:
    std::string _message;

   public:
    ConfigException();
    ConfigException(std::string message);
    ConfigException(const ConfigException &copy);
    ConfigException &operator=(const ConfigException &copy);
    virtual ~ConfigException() throw();
    virtual const char *what() const throw();
};

#endif
