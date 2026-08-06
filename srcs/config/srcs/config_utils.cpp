#include "../includes/webserv.hpp"

std::string fileReading(std::ifstream &open_file) {
    std::stringstream buffer;

    buffer << open_file.rdbuf();
    if (buffer.fail()) throw ConfigException("File read failed");
    return (buffer.str());
}
