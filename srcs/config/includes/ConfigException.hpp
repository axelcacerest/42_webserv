#ifndef CONFIGEXCEPTION_HPP
#define CONFIGEXCEPTION_HPP

#include <string>

class	ConfigException: public std::exception
{
	private:
		std::string	_message;
	public:
		//ADD CANON FORM
		ConfigException();
		ConfigException(std::string message);
		//ConfigException(ConfigException &copy);
		//assignment operator goes here.
		virtual ~ConfigException() throw();
		virtual const char*	what() const throw();
};

#endif
