#include "../includes/webserv.hpp"

//AS A REMINDER, DESTRUCTORS CANT HAVE EXCEPTIONS, THEY HAVE TO BE CALLED OUTSIDE.

void  checkFile(const std::string &file, std::ifstream &open_file)
{
  //CHECKS IF FILE IS VALID AND OPENS IT.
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
  //HERE TOKENIZER SHOULD HAVE THE NEEDED VECTOR OF TOKENS WITH INFO
  //AND PARSING SHOULD START TO RETURN THE VECTOR OF SERVERS.
  parser.createServers();
  //AFTER THIS THE VECTOR OF SERVERS WOULD BE DONE AND IT WOULD BE SOCKET MOMENT.
}

int main(int ac, char *av[])
{
  try
  {
    runServer(ac, av);
  }
  //KINDA CONFUSED WITH WHAT THE DIFFERENCE BETWEEN THESE 2 EXCEPTION CALLS
  //MIGHT MEAN, NEED TO UNDERSTAND IT BETTER BEFORE MOVING ON.
  /*catch (const configException &exc)
  {
    std::cerr << exc.what() << std::endl;
    return (1);
  }*/
  catch (const std::exception &exc)
  {
    std::cerr << exc.what() << std::endl;
    return (1);
  }
  std::cout << "File is functional" << std::endl;
}
