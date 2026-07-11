#ifndef TOKEN_HPP
#define TOKEN_HPP

#include <string>

class	Token
{
	public:
		//LIKELY REMOVE THE TYPE ENUM, I DON'T THINK I NEED IT, WASTE OF TYPING.
		//INSTEAD BETTER IMPLEMENT _POS AND _LINE VARIABLES FOR ERROR MANAGEMENT.
		enum	Type
		{
			WORD,
			BRACKET_R,
			BRACKET_L,
			SCOLON
		};
	private:
		std::string	_value;
		Type		_type;
		int		_pos;	//TO KNOW WHERE EVERY TOKEN IS LOCATED, MAYBE NOT NEEDED.
		int		_line;	//ALSO TO KNOW WHERE EVERY TOKEN IS LOCATED, MAYBE NOT NEEDED.
	public:
		//ADD _POS AND _LINE IMPLEMENTATIONS TO CONSTRUCTORS IF I END UP ADDING THEM.
		Token();
		Token(std::string val, Type typ);
		Token(const Token &copy);
		Token	&operator=(const Token &copy);
		~Token();
		std::string	getValue(void) const;
		int	getType(void) const;
};

#endif
