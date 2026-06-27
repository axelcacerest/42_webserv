#ifndef SERVER_HPP
#define SERVER_HPP

#include "Location.hpp"

#include <vector>
#include <cstring>
#include <cstdlib>

class   Server
{
        private:
                //HERE WE HAVE ALL OF THE NEEDED VALUES OF A SERVER BLOCK.
                //UNSURE IF THE VALUES OF A LOCATION BLOCK CAN BE SHARED WITH THE SERVERS.
                std::string     _server_name;
                int             _listen;
                std::string     _root_dir;
                int             _max_size;
                //ARE ERROR PAGES SAVED AS A VECTOR (THERE CAN BE MANY), OR IS THERE A VAR FOR EACH?
                std::vector<Location> _locations;
        public:
                //MAYBE MORE CONSTRUCTORS NEEDED, IDK TBH.
                Server();
                Server(const Server &copy);
                Server &operator=(const Server &copy);
                ~Server();
                void  setMaxSize(std::string value);
                void  setName(std::string value);
                void  setListen(std::string value);
};

#endif
