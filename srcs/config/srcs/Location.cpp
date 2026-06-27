#include "../includes/Location.hpp"

//STUFF COMING SOON, WAIT A BIT.

Location::Location()
{
  //IM ASSUMING EMPTY
}

Location::Location(const Location &copy)
{
  *this = copy;
}

//REMEMBER TO MAKE SURE EVERY VARIABLE IS COPIED, I STILL NEED TO ADD MORE.

Location  &Location::operator=(const Location &copy)
{
  if (this != &copy)
  {
    this->_root_dir = copy._root_dir;
    this->_autoindex = copy._autoindex;
    this->_max_size = copy._max_size;
    //METHODS IS AN ARRAY OF STRINGS, LIKELY HAVE TO ITERATE TO PROPERLY COPY.
    this->_methods = copy._methods;
  }
  return (*this);
}

Location::~Location()
{
  //LIKELY FREE THINGS OR SOMETHING.
}
