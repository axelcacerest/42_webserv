#ifndef TOKENIZER_HPP
#define TOKENIZER_HPP

#include "Token.hpp"

#include <vector>
#include <string>

class	Tokenizer
{
	private:
		std::string		_saved_file;
                std::vector<Token>	_tokens;
                int			_curr;
		//NOT SURE IF MORE STUFF IS NEEDED, IDK.
	public:
		//ADD GENERAL CANON FORM CONST, PUT VALS IN CONSTRUCTOR OR SETTERS?
		Tokenizer();
		Tokenizer(std::string saved_file);
		//Tokenizer(Tokenizer &copy);
		//assignment operator goes here.
		~Tokenizer();
};

#endif
