#ifndef ROUTER_HPP
#define ROUTER_HPP

#include <map>
#include <string>

#include "Request.hpp"
#include "Server.hpp"

// Defines the decision outcome returned by the Router
struct HandlerResult {
    enum Type {
        STATIC_FILE,
        DIRECTORY_LISTING,
        CGI_EXECUTE,
        REDIRECT,
        ERROR_PAGE,
        FILE_UPLOAD,
        FILE_DELETE
    };

    Type            type;
    std::string     filesystem_path;
    std::string     redirect_url;
    std::string     created_uri;
    int             redirect_code;
    int             error_code;
    const Location *location;
    std::string     cgi_interpreter;
    std::string     script_uri;
    std::string     path_info;
    std::string     script_name;

    HandlerResult()
        : type(ERROR_PAGE), redirect_code(0), error_code(0), location(NULL) {}
};

class Router {
   public:
    // Core routing method. Takes a request and the server config, and returns
    // the handler decision.
    static HandlerResult route(const Request &request, const Server &config);

    // Helper: Resolve a URI to a local filesystem path based on location
    // root/alias rules
    static std::string resolvePath(const std::string &uri, const Location &loc,
                                   const Server &server);

   private:
    static bool findCgiScript(const std::string                        &uri,
                              const std::map<std::string, std::string> &cgis,
                              const Location &loc, const Server &server,
                              std::string &cgiExt, std::string &cleanUri,
                              std::string &pathInfo);
};

#endif
