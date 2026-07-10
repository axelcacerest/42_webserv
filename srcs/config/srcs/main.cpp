#include "../includes/webserv.hpp"

//AS A REMINDER, DESTRUCTORS CANT HAVE EXCEPTIONS, THEY HAVE TO BE CALLED OUTSIDE.

//MAKE SURE NO EMPTY VALUES ARE ACCEPTED ANYWHERE IN THE FILE.

//I LIMITED RETURN CODES TO ABOVE 300 AND BELOW 400, BUT IDK IF THAT MIGHT BE RIGHT.

//ADD CHECKS TO LIMIT DUPLICATED DIRECTIVES IN THE CODE, EXCEPT LOCATION BLOCKS.

//CLEAN CODE, REMOVE TOKENIZER ENUMS AND ADD LINE/POS TO EACH TOKEN IF POSSIBLE.

//WHICH VALUES HAVE TO BE SET TO SOMETHING DEFAULT IN THE SERVER/LOCATION
//CONSTRUCTORS, AND WHICH ONES HAVE TO BE SIMPLY INITIALIZED?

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
