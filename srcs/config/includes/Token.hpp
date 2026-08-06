#ifndef TOKEN_HPP
#define TOKEN_HPP

#include <string>

class Token {
   private:
    std::string _value;

   public:
    Token();
    Token(std::string val);
    Token(const Token &copy);
    Token &operator=(const Token &copy);
    ~Token();
    std::string getValue(void) const;
};

#endif
