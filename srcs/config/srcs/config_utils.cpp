#include "../includes/webserv.hpp"

std::string fileReading(std::ifstream &open_file)
{
  std::stringstream buffer;

  buffer << open_file.rdbuf();
  if (buffer.fail())
    throw ConfigException("File read failed");
  return (buffer.str());
}

bool  isNumber(std::string &str)
{
  if (str.empty())
    return (false);
  for (size_t i = 0; i < str.size(); i++)
  {
    if (!std::isdigit(str[i]))
      return (false);
  }
  return (true);
}
