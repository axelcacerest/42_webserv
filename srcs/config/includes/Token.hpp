#ifndef TOKEN_HPP
#define TOKEN_HPP

#include <string>

class	Token
{
	public:
		enum	Type
		{
			WORD,
			BRACKET_R,
			BRACKET_L,
			SCOLON
			//I COULD ADD AN END TOKEN IF IT WAS NEEDED, IT COULD
			//BE USEFUL TO IDENTIFY THE END OF THE TOKENS STREAM.
		};
	private:
		std::string	_value;
		Type		_type;
		int		_pos;
		int		_line;	//TO KNOW WHERE EVERY TOKEN IS LOCATED, MAYBE NOT NEEDED.
	public:
		//ADD CANON FORM, PUT VALS IN CONSTRUCTOR OR SETTER? AND ADD POS AND LINE.
		Token();
		Token(std::string val, Type typ);
		//Token(Token &copy);
		//assignment operator goes here.
		~Token();
		std::string	getValue(void) const;
		int	getType(void) const;
};

#endif
