#ifndef SERVER_HPP
#define SERVER_HPP

#include "Location.hpp"

#include <vector>
#include <map>
#include <cstring>
#include <cstdlib>

class   Server
{
        private:
                //HERE WE HAVE ALL OF THE NEEDED VALUES OF A SERVER BLOCK.
                //UNSURE IF THE VALUES OF A LOCATION BLOCK CAN BE SHARED WITH THE SERVERS.
                int             _listen;
                std::string     _host;
                std::string     _root_dir;
                long            _max_size;
                std::vector<Location> _locations;
                std::string     _index;
                std::map<int, std::string>      _error_pages;
                std::string     _server_name;
        public:
                Server();
                Server(const Server &copy);
                Server &operator=(const Server &copy);
                ~Server();
                void    setErrorPages(std::string value, int error_code);
                std::map<int, std::string>      getErrorPages(void) const;
                std::string     getErrorPage(int error_code) const;
                void    setMaxSize(std::string value);
                long    getMaxSize(void) const;
                void    setName(std::string value);
                std::string    getName(void) const;
                void    setIndex(std::string value);
                std::string    getIndex(void) const;
                void    setRootDir(std::string value);
                std::string    getRootDir(void) const;
                void    setListen(std::string value);
                int     getListen(void) const;
                std::string    getHost(void) const;
                void    setLocation(Location &location);
                void    setDefaultSize(void);
                void    printErrors(void);
                void    print(void);
				const std::vector<Location>& getLocations(void) const;
				const Location* matchLocation(const std::string& uri) const;
};

#endif
