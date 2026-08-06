#ifndef LOCATION_HPP
#define LOCATION_HPP

#include <map>
#include <string>
#include <vector>

class Location {
   private:
    std::string                        _path;
    std::string                        _root_dir;
    long                               _max_size;
    std::string                        _index;
    bool                               _autoindex;
    bool                               _has_autoindex;
    std::string                        _upload_dir;
    int                                _ret_code;
    std::string                        _ret_target;
    std::map<std::string, std::string> _cgi;
    long                               _cgi_timeout;
    bool                               _has_cgi_timeout;
    bool                               _session_enabled;
    std::vector<std::string>           _methods;

   public:
    Location();
    Location(const Location &copy);
    Location &operator=(const Location &copy);
    ~Location();
    void setCGITimeout(std::string value);
    long getCGITimeout(void) const;
    bool hasCGITimeout(void) const;
    void setCgis(std::vector<std::string> exts, std::vector<std::string> paths);
    std::map<std::string, std::string> getCgis(void) const;
    void                     setReturn(std::string value, int ret_code);
    int                      getReturnCode(void) const;
    std::string              getReturnTarget(void) const;
    void                     setUpload(std::string value);
    std::string              getUpload(void) const;
    void                     setAutoindex(std::string value);
    bool                     getAutoindex(void) const;
    void                     setMethod(std::string str);
    std::vector<std::string> getMethods(void) const;
    void                     setLocMaxSize(std::string value);
    long                     getLocMaxSize(void) const;
    void                     setLocIndex(std::string value);
    std::string              getLocIndex(void) const;
    void                     setLocRootDir(std::string value);
    std::string              getLocRootDir(void) const;
    void                     setLocPath(std::string value);
    std::string              getLocPath(void) const;
    void                     setSessionEnabled(std::string value);
    bool                     getSessionEnabled(void) const;
    void                     printMethods(void) const;
    void                     printCgi(void) const;
    void                     print(void);
    bool                     isMethodAllowed(const std::string &method) const;
    bool                     isRedirect() const;
    bool                     isCgi() const;
    bool                     hasUpload() const;
};

#endif
