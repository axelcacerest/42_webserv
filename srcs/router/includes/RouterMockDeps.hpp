#ifndef ROUTER_MOCK_DEPS_HPP
#define ROUTER_MOCK_DEPS_HPP

#include <string>
#include <vector>
#include <set>
#include <map>

// Mocking the Location class based on the 02_CONFIGURATION.md documentation
class Location {
public:
    std::string _path;
    std::string _root;
    std::string _index;
    std::set<std::string> _methods;
    bool _autoindex;
    std::string _redirect_url;
    int _redirect_code;
    std::string _upload_dir;
    std::string _cgi_ext;
    std::string _cgi_path;
    size_t _client_max_body_size;

    Location() : _autoindex(false), _redirect_code(0), _client_max_body_size(0) {}

    bool isMethodAllowed(const std::string& method) const {
        return _methods.find(method) != _methods.end();
    }
    bool isRedirect() const {
        return _redirect_code != 0 && !_redirect_url.empty();
    }
    bool isCgi() const {
        return !_cgi_ext.empty();
    }
    bool hasUpload() const {
        return !_upload_dir.empty();
    }
};

// Mocking the ServerBlock (named ServerBlock based on 02_CONFIGURATION.md design)
class ServerBlock {
public:
    std::string _host;
    int _port;
    std::string _server_name;
    std::string _root;
    size_t _client_max_body_size;
    std::map<int, std::string> _error_pages;
    std::vector<Location> _locations;

    ServerBlock() : _port(8080), _client_max_body_size(1048576) {}

    const Location* matchLocation(const std::string& uri) const {
        const Location* best_match = NULL;
        size_t max_len = 0;
        for (size_t i = 0; i < _locations.size(); ++i) {
            if (uri.find(_locations[i]._path) == 0) {
                if (_locations[i]._path.length() > max_len) {
                    max_len = _locations[i]._path.length();
                    best_match = &_locations[i];
                }
            }
        }
        return best_match;
    }
};

// Mocking the HttpRequest (based on 03_HTTP_PARSING.md documentation)
class HttpRequest {
public:
    std::string _method;
    std::string _path;
    std::string _body;

    const std::string& getMethod() const { return _method; }
    const std::string& getPath() const { return _path; }
    const std::string& getBody() const { return _body; }
};

#endif
