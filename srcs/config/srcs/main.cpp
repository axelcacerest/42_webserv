#include "../includes/webserv.hpp"

//AS A REMINDER, DESTRUCTORS CANT HAVE EXCEPTIONS, THEY HAVE TO BE CALLED OUTSIDE.

/*std::string fileReading(std::ifstream &open_file)
{
  //READS OPENED FILE AND SAVES IT
  std::stringstream buffer;

  buffer << open_file.rdbuf();
  if (buffer.fail())
    throw ConfigException("File read failed");
  return (buffer.str());
}*/

/*Tokenizer  tokenizeFile(std::ifstream &open_file)
{
  //THIS SAVES THE FILE INTO A STRING AND LATER TOKENIZES ITS CONTENTS.
  //A VECTOR OF TOKENS GOES INSIDE OF THE TOKENIZER OBJECT, EACH TOKEN BEING AN OBJECT.
  //THEN WE RETURN SAID TOKENIZER, WHICH WILL BE USED TO CREATE THE SERVERS LATER.
  std::string saved_file;

  saved_file = fileReading(open_file);
  if (saved_file.empty())
    throw ConfigException("Error reading file");
  Tokenizer tokenizer(saved_file);
  tokenizer.tokenize();
  //DO I HAVE TO DO SOMETHING ELSE HERE, OR JUST RETURN AFTER TOKENIZATION?
  return (tokenizer);
}*/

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
  parser._tokenizer = tokenizeFile(open_file);
  //HERE TOKENIZER SHOULD HAVE THE NEEDED VECTOR OF TOKENS WITH INFO
  //AND PARSING SHOULD START TO RETURN THE VECTOR OF SERVERS.
  //servers = parseTokens(tokenizer);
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
