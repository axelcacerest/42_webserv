#ifndef LOCATION_HPP
#define LOCATION_HPP

#include <vector>
#include <string>

class   Location
{
        private:
                std::string     _path;
                std::string     _root_dir;
                long            _max_size;
                std::string     _index;
                bool            _autoindex;
                bool            _has_autoindex;
                std::string     _upload_dir;
                int             _ret_code;
                std::string     _ret_target;
                std::string     _cgi_ext;
                std::string     _cgi_path;
				std::string		_alias;
                long            _cgi_timeout;
                std::vector<std::string>        _methods;
        public:
                Location();
                Location(const Location &copy);
                Location &operator=(const Location &copy);
                ~Location();
                void    setCGITimeout(std::string value);
                long    getCGITimeout(void) const;
                void    setCgi(std::string path, std::string extension);
                std::string     getCgiExt(void) const;
                std::string     getCgiPath(void) const;
                void    setReturn(std::string value, int ret_code);
                int     getReturnCode(void) const;
                std::string     getReturnTarget(void) const;
                void    setUpload(std::string value);
                std::string     getUpload(void) const;
                void    setAutoindex(std::string value);
                bool    getAutoindex(void) const;
                void    setMethod(std::string str);
                std::vector<std::string>        getMethods(void) const;
                void    setLocMaxSize(std::string value);
                long    getLocMaxSize(void) const;
                void    setLocIndex(std::string value);
                std::string     getLocIndex(void) const;
                void    setLocRootDir(std::string value);
                std::string     getLocRootDir(void) const;
                void    setLocPath(std::string value);
                std::string     getLocPath(void) const;
                void    setDefaultCGITimeout(void);
				void	setAlias(std::string value);
				std::string	getAlias(void) const;
                void    printMethods(void) const;
                void    print(void);
                bool    isMethodAllowed(const std::string& method) const;
                bool    isRedirect() const;
                bool    isCgi() const;
                bool    hasUpload() const;
};

#endif
