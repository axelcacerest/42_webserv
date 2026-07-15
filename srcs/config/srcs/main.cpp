#include "../includes/webserv.hpp"

//AS A REMINDER, DESTRUCTORS CANT HAVE EXCEPTIONS, THEY HAVE TO BE CALLED OUTSIDE.

//MAKE SURE NO EMPTY VALUES ARE ACCEPTED ANYWHERE IN THE FILE.

//I LIMITED RETURN CODES TO ABOVE 300 AND BELOW 400, BUT IDK IF THAT MIGHT BE RIGHT.

//ADD CHECKS TO LIMIT DUPLICATED DIRECTIVES IN THE CODE, EXCEPT LOCATION BLOCKS.

//CLEAN CODE, REMOVE TOKENIZER ENUMS AND ADD LINE/POS TO EACH TOKEN IF POSSIBLE.

//WHICH VALUES HAVE TO BE SET TO SOMETHING DEFAULT IN THE SERVER/LOCATION
//CONSTRUCTORS, AND WHICH ONES HAVE TO BE SIMPLY INITIALIZED?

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
