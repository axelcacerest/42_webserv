#ifndef SERVER_HPP
#define SERVER_HPP

#include "Location.hpp"

#include <vector>
#include <cstring>

class   Server
{
        private:
                //HERE WE HAVE ALL OF THE NEEDED VALUES OF A SERVER BLOCK.
                //UNSURE IF I CAN PUT VALUES OF LOCATION BLOCK INSIDE OF THE SERVERS.
                //AND LIKELY AN ARRAY OF LOCATION BLOCKS, SO LIKELY A NEW LOCATION CLASS.
                std::string     server_name;
                int             listen;
                std::string     root_dir;
                int             max_size;
                //ARE ERROR PAGES SAVED AS A VECTOR (THERE CAN BE MANY), OR IS THERE A VAR FOR EACH?
                std::vector<Location> locations;
        public:
                Server();
                //Server(const Server &copy);
                //Server &operator=(const Server &copy);
                ~Server();
};

#endif
