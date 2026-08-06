#ifndef SERVER_HPP
#define SERVER_HPP

#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>

#include "Location.hpp"

class Server {
   private:
    int                        _listen;
    std::string                _host;
    std::string                _root_dir;
    long                       _max_size;
    std::vector<Location>      _locations;
    std::string                _index;
    std::map<int, std::string> _error_pages;
    std::vector<std::string>   _server_names;
    long                       _idle_timeout;
    long                       _cgi_timeout;

   public:
    Server();
    Server(const Server& copy);
    Server& operator=(const Server& copy);
    ~Server();
    void                       setCGITimeout(std::string value);
    long                       getCGITimeout(void) const;
    void                       setIdleTimeout(std::string value);
    long                       getIdleTimeout(void) const;
    void                       setErrorPages(std::string value, int error_code);
    std::map<int, std::string> getErrorPages(void) const;
    std::string                getErrorPage(int error_code) const;
    void                       setMaxSize(std::string value);
    long                       getMaxSize(void) const;
    const std::vector<std::string>& getNames(void) const;
    void                            addName(const std::string& name);
    void                            setIndex(std::string value);
    std::string                     getIndex(void) const;
    void                            setRootDir(std::string value);
    std::string                     getRootDir(void) const;
    void                            setListen(std::string value);
    int                             getListen(void) const;
    std::string                     getHost(void) const;
    void                            setLocation(Location& location);
    void                            setDefaultCGITimeout(void);
    void                            setDefaultIdleTimeout(void);
    void                            setDefaultSize(void);
    void                            printErrors(void);
    void                            print(void);
    const std::vector<Location>&    getLocations(void) const;
    const Location*                 matchLocation(const std::string& uri) const;
};

#endif
