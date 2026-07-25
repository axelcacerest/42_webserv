#ifndef ROUTER_HPP
#define ROUTER_HPP

#include "../../http/includes/Request.hpp"
#include "Server.hpp"
#include <string>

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

  Type type;
  std::string filesystem_path;
  std::string redirect_url;
  int redirect_code;
  int error_code;
  const Location *location;
  std::string cgi_interpreter;
  std::string script_uri;
  std::string path_info;
  std::string script_name;

  HandlerResult()
      : type(ERROR_PAGE), redirect_code(0), error_code(0), location(NULL) {}
};

class Router {
public:
  // Core routing method. Takes a request and the server config, and returns the
  // handler decision.
  HandlerResult route(const Request &request, const Server &config) const;

  // Helper: Resolve a URI to a local filesystem path based on location
  // root/alias rules
  std::string resolvePath(const std::string &uri, const Location &loc,
                          const Server &server) const;
                          
private:
  std::string splitCgiPathInfo(const std::string &uri, const std::string &cgiExt,
                               std::string &cleanUri) const;
};

#endif
