#include "../includes/Parser.hpp"

//IT WOULD BE NICE TO MANAGE ERRORS WITH TRY CATCH, BUT THATS FOR ANOTHER DAY.

std::string fileReading(std::ifstream &open_file)
{
  //CAN I USE STRINGSTREAM TO READ FROM THE FILE? IS THAT A VALID NORM THING?
  //IF NOT, CHANGE IT TO USING USING GETLINE.
  std::stringstream buffer;

  buffer << open_file.rdbuf();
  if (buffer.fail())
  {
    std::cerr << "Buffer read failed" << std::endl;
    return (NULL);
  }
  return (buffer.str());
}

bool  parseFile(std::ifstream &open_file)
{
  //THIS SAVES THE FILE INTO A STRING AND LATER TOKENIZES ITS CONTENTS.
  //THE TOKENS GO INSIDE OF THE TOKENIZER OBJECT, EACH TOKEN BEING AN OBJECT.
  //THEN WE WILL CREATE A VECTOR OF SERVERS AND LOCATIONS WITH SAID TOKENS,
  //AND THE SERVER VECTOR WILL BE IN THE PARSE CLASS.
  std::string saved_file;

  saved_file = fileReading(open_file);
  if (saved_file.empty())
  {
    std::cerr << "Error reading the file, I cry now" << std::endl;
    return (false);
  }
  Tokenizer tokenizer(saved_file);
  //TO CHECK FILE SAVES PROPERLY.
  //std::cout << saved_file << std::endl;
  
  //PROPERLY SAVE TOKENS INSIDE THE TOKENIZER, THEN PARSE THEM.
  //std::vector<Token> tokens = tokenizer.tokenize();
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
  //SIMPLIFY THE MESS OF CONDITIONAL LOGIC FOR THE FUTURE.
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
