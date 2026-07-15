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

void  checkFile(const std::string &file, std::ifstream &open_file)
{
  int dot = 0;

  if (file.empty())
    throw ConfigException("File not found");
  dot = file.rfind('.');
  if ((unsigned long)dot == std::string::npos || file.substr(dot) != ".conf")
    throw ConfigException("File must end in .conf");
  open_file.open(file.c_str());
  if (!open_file.is_open())
    throw ConfigException("Error opening file");
}

void  runServer(int ac, char *av[])
{
  Parser    parser;
  std::ifstream open_file;

  if (ac < 2)
    checkFile("conf/default.conf", open_file);
  else if (ac == 2)
    checkFile(av[1], open_file);
  else
    throw ConfigException("Invalid number of args passed, only 0 or 1");
  parser.setTokenizer(open_file);
  parser.createServers();
  parser.printDebug();
  //AFTER THIS THE VECTOR OF SERVERS WOULD BE DONE AND IT WOULD BE SOCKET MOMENT.
}
