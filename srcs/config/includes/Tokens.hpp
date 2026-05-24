#ifndef TOKENS_HPP
#define TOKENS_HPP

#include "Parser.hpp"

class	Tokens
{
	public:
		enum	Type
		{
			WORD,
			BRACKET_L,
			BRACKET_R,
			SCOLON
			//I COULD ADD AN END TOKEN IF IT WAS NEEDED, IT COULD
			//BE USEFUL TO IDENTIFY THE END OF THE TOKENS STREAM.
		};
	private:
		std::string	_value;
		Type		_type;
		int		_pos;
		int		_line;	//MAYBE TO KNOW WHERE EVERY TOKEN IS LOCATED, MAYBE NOT NEEDED.
	public:
		//ADD GENERAL CANON FORM CONST, PUT VALS IN CONST OR SETTER?
		Tokens();
		Tokens(Tokens &copy);
		~Tokens();
};

#endif
