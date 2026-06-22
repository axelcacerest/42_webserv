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
		//THE INT _CURR MIGHT BE USELESS, UNSURE IF MORE STUFF IS NEEDED, IDK.
	public:
		//ADD GENERAL CANON FORM.
		Tokenizer();
		Tokenizer(std::string saved_file);
		//Tokenizer(Tokenizer &copy);
		//assignment operator goes here.
		~Tokenizer();
		Tokenizer	tokenizeFile(std::ifstream &open_file);
		void	tokenize(void);
		void	tokenizeWords(int *pos);
		void	printTokens(void);
};

#endif
