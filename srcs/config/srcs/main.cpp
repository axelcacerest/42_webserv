#include "../includes/Parser.hpp"

//IT WOULD BE NICE TO MANAGE ERRORS WITH TRY CATCH, BUT THATS FOR ANOTHER DAY.

bool  parseFile(std::ifstream &open_file)
{
  //THIS SAVES THE FILE INTO A STRING AND LATER TOKENIZES ITS CONTENTS.
  //Parser  parser;

  if (!open_file)
  {
    std::cerr << "No file received" << std::endl;
    return (false);
  }
  return (true);
}

bool checkFile(const std::string &file)
{
  int dot = 0;

  if (file.empty())
  {
    std::cerr << "File not found" << std::endl;
    return (false);
  }
  dot = file.rfind('.');
  if ((unsigned long)dot == std::string::npos || file.substr(dot) != ".conf")
  {
    std::cerr << "File not valid" << std::endl;
    return (false);
  }
  std::ifstream open_file(file.c_str());
  if (!open_file.is_open())
  {
    std::cerr << "Error opening file" << std::endl;
    return (false);
  }
  if (parseFile(open_file) == false)
  {
    std::cerr << "Some error in parsing" << std::endl;
    return (false);
  }
  return (true);
}

int main(int ac, char *av[])
{
  //SIMPLIFY THE CONDITIONAL LOGIC FOR THE FUTURE.
  if (ac < 2)
  {
    if (checkFile("conf/default.conf") == false)
    {
      std::cerr << "Default config file has some problems" << std::endl;
      return (-1);
    }
  }
  else if (ac == 2)
  {
    if (checkFile(av[1]) == false)
    {
      std::cerr << "Config file has something wrong OwO" << std::endl;
      return (-1);
    }
  }
  else
  {
    std::cerr << "Invalid number of args passed, only 1 or 0" << std::endl;
    return (-1);
  }
  std::cout << "File is functional" << std::endl;
}
