#include "../includes/Parser.hpp"

std::string fileReading(std::ifstream &open_file)
{
  //READS OPENED FILE AND SAVES IT
  std::stringstream buffer;

  buffer << open_file.rdbuf();
  if (buffer.fail())
    throw ConfigException("File read failed");
  return (buffer.str());
}
