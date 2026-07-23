#include "../includes/webserv.hpp"

//I LIMITED RETURN CODES TO ABOVE 300 AND BELOW 400, BUT IDK IF THAT MIGHT BE RIGHT.

//CLEAN CODE, REMOVE TOKENIZER ENUMS AND ADD LINE/POS TO EACH TOKEN IF POSSIBLE.

int main(int ac, char *av[])
{
  try
  {
    runServer(ac, av);
  }
  catch (const ConfigException &exc)
  {
    std::cerr << exc.what() << std::endl;
    return (1);
  }
  catch (const std::exception &exc)
  {
    std::cerr << exc.what() << std::endl;
    return (1);
  }
  std::cout << "File is functional" << std::endl;
}
