#ifndef TOKENIZER_HPP
#define TOKENIZER_HPP

#include "Token.hpp"
#include "Server.hpp"

#include <vector>
#include <string>

class	Tokenizer
{
	private:
		std::string		_saved_file;
		std::vector<Token>	_tokens;
		size_t			_curr;
		//UNSURE IF MORE STUFF IS NEEDED, IDK.
	public:
		Tokenizer();
		Tokenizer(std::string saved_file);
		Tokenizer(const Tokenizer &copy);
		Tokenizer	&operator=(const Tokenizer &copy);
		~Tokenizer();
		Tokenizer	tokenizeFile(std::ifstream &open_file);
		Token	&current(void);
		void	expect(std::string str);
		void	tokenizeWords(int *pos);
		void	tokenize(void);
		void	parseMaxSize(Server &server);
		void	parseName(Server &server);
		void	parseListen(Server &server);
		std::vector<Server>	parseServers(void);
		void	printTokens(void);
};

#endif
