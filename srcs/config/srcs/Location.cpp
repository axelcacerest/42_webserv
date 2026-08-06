#include "../includes/webserv.hpp"

Location::Location()
    : _path(""),
      _root_dir(""),
      _max_size(0),
      _index(""),
      _autoindex(false),
      _has_autoindex(false),
      _upload_dir(""),
      _ret_code(0),
      _ret_target(""),
      _cgi_timeout(0),
      _has_cgi_timeout(false),
      _session_enabled(false) {}

Location::Location(const Location &copy) {
    *this = copy;
}

Location &Location::operator=(const Location &copy) {
    if (this != &copy) {
        this->_path            = copy._path;
        this->_root_dir        = copy._root_dir;
        this->_index           = copy._index;
        this->_autoindex       = copy._autoindex;
        this->_has_autoindex   = copy._has_autoindex;
        this->_max_size        = copy._max_size;
        this->_upload_dir      = copy._upload_dir;
        this->_ret_code        = copy._ret_code;
        this->_ret_target      = copy._ret_target;
        this->_cgi             = copy._cgi;
        this->_cgi_timeout     = copy._cgi_timeout;
        this->_has_cgi_timeout = copy._has_cgi_timeout;
        this->_methods         = copy._methods;
        this->_session_enabled = copy._session_enabled;
    }
    return (*this);
}

Location::~Location() {}

void Location::setCGITimeout(std::string value) {
    if (_has_cgi_timeout)
        throw ConfigException("Duplicated cgi_timeout directive");
    if (!Utils::isNumber(value) || !Utils::safeStrToLong(value, _cgi_timeout) ||
        _cgi_timeout <= 0)
        throw ConfigException("Invalid cgi_timeout value");
    _has_cgi_timeout = true;
}

long Location::getCGITimeout(void) const {
    return (_cgi_timeout);
}

bool Location::hasCGITimeout(void) const {
    return (_has_cgi_timeout);
}

void Location::setCgis(std::vector<std::string> exts,
                       std::vector<std::string> paths) {
    if (exts.size() != paths.size())
        throw ConfigException("Missing CGI extensions or paths");
    for (size_t i = 0; i < exts.size(); i++) _cgi[exts[i]] = paths[i];
}

std::map<std::string, std::string> Location::getCgis(void) const {
    return (_cgi);
}

void Location::setReturn(std::string value, int ret_code) {
    if (value == ";" || value == "{" || value == "}")
        throw ConfigException("Unexpected token found");
    _ret_code   = ret_code;
    _ret_target = value;
}

int Location::getReturnCode(void) const {
    return (_ret_code);
}

std::string Location::getReturnTarget(void) const {
    return (_ret_target);
}

void Location::setUpload(std::string value) {
    if (_upload_dir != "") throw ConfigException("Duplicated upload directive");
    if (value == ";" || value == "{" || value == "}")
        throw ConfigException("Unexpected token found");
    _upload_dir = value;
}

std::string Location::getUpload(void) const {
    return (_upload_dir);
}

void Location::setAutoindex(std::string value) {
    if (_has_autoindex == true)
        throw ConfigException("Duplicated autoindex directive");
    if (value == "off") {
        _autoindex     = false;
        _has_autoindex = true;
        return;
    } else if (value == "on") {
        _autoindex     = true;
        _has_autoindex = true;
        return;
    } else
        throw ConfigException("Invalid autoindex value");
}

bool Location::getAutoindex(void) const {
    return (_autoindex);
}

void Location::setMethod(std::string str) {
    if (str != "GET" && str != "POST" && str != "DELETE" && str != "HEAD")
        throw ConfigException("Invalid method");
    for (std::vector<std::string>::iterator it = _methods.begin();
         it != _methods.end(); ++it) {
        if (*it == str) throw ConfigException("Error, duplicated method");
    }
    _methods.push_back(str);
}

std::vector<std::string> Location::getMethods(void) const {
    return (_methods);
}

void Location::setLocMaxSize(std::string value) {
    if (_max_size != 0)
        throw ConfigException("Duplicated client_max_size directive");
    if (!Utils::parseSizeWithSuffix(value, _max_size) || _max_size <= 0)
        throw ConfigException("Invalid client max size");
}

long Location::getLocMaxSize(void) const {
    return (_max_size);
}

void Location::setLocIndex(std::string value) {
    if (_index != "") throw ConfigException("Duplicated index directive");
    if (value == ";" || value == "{" || value == "}")
        throw ConfigException("Unexpected token found");
    _index = value;
}

std::string Location::getLocIndex(void) const {
    return (_index);
}

void Location::setLocRootDir(std::string value) {
    if (_root_dir != "") throw ConfigException("Duplicated root directive");
    if (value == ";" || value == "{" || value == "}")
        throw ConfigException("Unexpected token found");
    _root_dir = value;
}

std::string Location::getLocRootDir(void) const {
    return (_root_dir);
}

void Location::setLocPath(std::string value) {
    if (value == ";" || value == "{" || value == "}")
        throw ConfigException("Unexpected token found");
    _path = value;
}

std::string Location::getLocPath(void) const {
    return (_path);
}

void Location::setSessionEnabled(std::string value) {
    if (value == "on") {
        _session_enabled = true;
    } else if (value == "off") {
        _session_enabled = false;
    } else {
        throw ConfigException("Invalid session directive value");
    }
}

bool Location::getSessionEnabled() const {
    return _session_enabled;
}

void Location::printMethods(void) const {
    for (std::vector<std::string>::const_iterator it = _methods.begin();
         it != _methods.end(); ++it)
        std::cout << *it << std::endl;
}

void Location::printCgi(void) const {
    for (std::map<std::string, std::string>::const_iterator it = _cgi.begin();
         it != _cgi.end(); ++it) {
        std::cout << "CGI extension: " << it->first
                  << " path is: " << it->second << std::endl;
    }
}

void Location::print(void) {
    std::cout << "Location path: " << _path << std::endl;
    std::cout << "Max size: " << _max_size << std::endl;
    std::cout << "Root dir: " << _root_dir << std::endl;
    std::cout << "Index: " << _index << std::endl;
    std::cout << "Autoindex: " << _autoindex << std::endl;
    std::cout << "Upload dir: " << _upload_dir << std::endl;
    std::cout << "Return code: " << _ret_code << std::endl;
    std::cout << "Return target: " << _ret_target << std::endl;
    std::cout << "CGI timeout: " << _cgi_timeout << std::endl;
    std::cout << "Methods: " << std::endl;
    printMethods();
    std::cout << "CGI: " << std::endl;
    printCgi();
}

bool Location::isMethodAllowed(const std::string &method) const {
    if (_methods.empty()) {
        return true;
    }
    for (std::vector<std::string>::const_iterator it = _methods.begin();
         it != _methods.end(); ++it) {
        if (*it == method) {
            return true;
        }
    }
    return false;
}

bool Location::isRedirect() const {
    if (!_ret_target.empty() && _ret_code != 0) {
        return true;
    }
    return false;
}

bool Location::isCgi() const {
    return !_cgi.empty();
}

bool Location::hasUpload() const {
    return !_upload_dir.empty();
}
