#include "../includes/Token.hpp"

Token::Token() : _value("") {}

Token::Token(std::string val) {
    _value = val;
}

Token::Token(const Token &copy) {
    *this = copy;
}

Token &Token::operator=(const Token &copy) {
    if (this != &copy) {
        this->_value = copy._value;
    }
    return (*this);
}

Token::~Token() {}

std::string Token::getValue(void) const {
    return (_value);
}
