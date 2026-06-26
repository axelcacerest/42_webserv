#include "../includes/Router.hpp"
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include <sstream>
#include "../../http/includes/http.hpp"


std::string Router::resolvePath(const std::string& uri, const Location& loc, const ServerBlock& server) const {
    // TODO: Implement filesystem path resolution
    // 1. Determine root (location root, fallback to server root)
    std::string root = loc._root;
    if (root.empty()) {
        root = server._root;
    }
    if (root.empty()) {
        root = "./";
    }
    // 2. Strip the matched location prefix from the URI
    std::string locPath = loc._path;
    std::string remainder = uri;

    if (uri.find(locPath)) {
        remainder = uri.substr(locPath.length());
    }
    // 3. Concatenate root + remainder
    std::string rawPath = root + "/" + remainder;
    // 4. Normalize the result and verify it doesn't escape the root (lexical check)
    std::string finalPath = normalizePath(rawPath);
    std::string normalizedRoot = normalizePath(root);

    return finalPath; 
}

HandlerResult Router::route(const Request& request, const ServerBlock& config) const {
    HandlerResult result;
    
    // Step 1: Match Location
    // const Location* loc = config.matchLocation(request.getPath());
    // if (!loc) { ... return 404 }

    // Step 2: Check method allowed
    // if (!loc->isMethodAllowed(request.getMethod())) { ... return 405 }

    // Step 3: Check client_max_body_size
    // if (request has body && exceeds loc->_client_max_body_size) { ... return 413 }

    // Step 4: Check redirect
    // if (loc->isRedirect()) { ... return REDIRECT }

    // Step 5: Handle POST upload specifically
    // if (request.getMethod() == "POST" && loc->hasUpload()) { ... return STATIC_FILE with upload_dir }

    // Step 6: Resolve filesystem path
    // std::string fs_path = resolvePath(request.getPath(), *loc, config);
    // if (fs_path.empty()) { ... return 400 (bad request/escapes root) }

    // Step 7: Check stat() and access()
    // struct stat st;
    // if (stat(fs_path.c_str(), &st) != 0) { ... return 404 }
    // if (access(fs_path.c_str(), R_OK) != 0) { ... return 403 }

    // Step 8: Handle Directories
    // if (S_ISDIR(st.st_mode)) {
    //    a. Check trailing slash (redirect if missing)
    //    b. Check index file (if exists, return STATIC_FILE)
    //    c. Check autoindex (if on, return DIRECTORY_LISTING)
    //    d. Else return 403
    // }

    // Step 9: Handle Regular Files
    // if (S_ISREG(st.st_mode)) {
    //    a. Check CGI extension match (return CGI_EXECUTE)
    //    b. Check DELETE method (return STATIC_FILE)
    //    c. Check POST method (return 405 - non-upload POSTs are invalid here)
    //    d. Else return STATIC_FILE (for GET)
    // }

    result.type = HandlerResult::ERROR_PAGE;
    result.error_code = 500;
    return result;
}
