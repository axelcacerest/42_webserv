#ifndef TOKENIZER_HPP
#define TOKENIZER_HPP

#include <string>
#include <vector>

#include "Server.hpp"
#include "Token.hpp"

class Tokenizer {
   private:
    std::string        _saved_file;
    std::vector<Token> _tokens;
    size_t             _curr;

   public:
    Tokenizer();
    Tokenizer(std::string saved_file);
    Tokenizer(const Tokenizer &copy);
    Tokenizer &operator=(const Tokenizer &copy);
    ~Tokenizer();
    Tokenizer tokenizeFile(std::ifstream &open_file);
    Token    &current(void);
    void      expect(std::string str);
    void      tokenizeWords(int *pos);
    void      tokenize(void);
    void      parseCGITimeout(Server &server);
    void      parseIdleTimeout(Server &server);
    void      parseErrorPage(Server &server);
    void      parseMaxSize(Server &server);
    void      parseName(Server &server);
    void      parseIndex(Server &server);
    void      parseRootDir(Server &server);
    void      parseListen(Server &server);
    void      setServerDefaults(Server &server);
    void      parseCGITimeout(Location &location);
    void      parseCgiExtensions(std::vector<std::string> &exts);
    void      parseCgiPaths(std::vector<std::string> &paths);
    void      parseReturn(Location &location);
    void      parseUpload(Location &location);
    void      parseAutoindex(Location &location);
    void      parseLocMaxSize(Location &location);
    void      parseMethods(Location &location);
    void      parseLocIndex(Location &location);
    void      parseLocRootDir(Location &location);
    void      parseLocPath(Location &location);
    void      parseSession(Location &location);
    void setLocationValues(Location &location, std::vector<std::string> exts,
                           std::vector<std::string> paths);
    std::vector<Server> parseServers(void);
    Location            parseLocations(void);
};

#endif
