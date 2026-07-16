#ifndef TOKEN_HPP
#define TOKEN_HPP

#include <string>

class	Token
{
	private:
		std::string	_value;
		int		_pos;	//TO KNOW WHERE EVERY TOKEN IS LOCATED, MAYBE NOT NEEDED.
		int		_line;	//ALSO TO KNOW WHERE EVERY TOKEN IS LOCATED, MAYBE NOT NEEDED.
	public:
		//ADD _POS AND _LINE IMPLEMENTATIONS TO CONSTRUCTORS IF I END UP ADDING THEM.
		Token();
		Token(std::string val);
		Token(const Token &copy);
		Token	&operator=(const Token &copy);
		~Token();
		std::string	getValue(void) const;
};

#endif
