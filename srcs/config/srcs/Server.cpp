#include "../includes/Server.hpp"

Server::Server()
{
  //IM ASSUMING EMPTY
}

Server::Server(const Server &copy)
{
  *this = copy;
}

//SAME THING AS OTHERS, MAKE SURE EVERYTHING IS COPIED PROPERLY.

Server  &Server::operator=(const Server &copy)
{
  if (this != &copy)
  {
    this->_listen = copy._listen;
    this->_server_name = copy._listen;
    this->_max_size = copy._max_size;
    this->_root_dir = copy._root_dir;
    this->_locations = copy._locations;
  }
  return (*this);
}

Server::~Server()
{
  //LIKELY FREE THINGS OR SOMETHING.
}

void  Server::setMaxSize(std::string value)
{
  //IS THIS AN ATOI OR ATOL/ETC?
  _max_size = std::atoi(value.c_str());
}

void  Server::setName(std::string value)
{
  _server_name = value;
}

void  Server::setListen(std::string value)
{
  _listen = std::atoi(value.c_str());
}
