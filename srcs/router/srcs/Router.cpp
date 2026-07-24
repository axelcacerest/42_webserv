#include "Router.hpp"
#include "http.hpp"
#include "StatusCodes.hpp"
#include <cstddef>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

std::string Router::resolvePath(const std::string &uri, const Location &loc,
                                const Server &server) const {

	// 1. Determine root (location root, fallback to server root)
	bool isAlias = true;
	std::string root = loc.getLocRootDir();

	if (root.empty()) {
		root = server.getRootDir();
		isAlias = false;
	}

	if (root.empty()) {
		root = "./";
		isAlias = false;
	}

	if (!root.empty() && root[0] != '/') {
		char cwd[4096];	
		if (getcwd(cwd, sizeof(cwd)) != NULL) {
			root = std::string(cwd) + "/" + root;
		}
	}

	// 2. Strip the matched location prefix from the URI (only if alias is true)
	std::string locPath = loc.getLocPath();
	std::string remainder = uri;

	if (isAlias && uri.find(locPath) == 0) {
		remainder = uri.substr(locPath.length());
	}
	// 3. Concatenate root + remainder
	std::string rawPath = root + "/" + remainder;
	// 4. Normalize the result and verify it doesn't escape the root (lexical
	// check)
	std::string finalPath = normalizePath(rawPath);
	std::string normalizedRoot = normalizePath(root);

	if (finalPath.find(normalizedRoot) != 0) {
		return "";
	}

	return finalPath;
}

HandlerResult Router::route(const Request &request,
                            const Server &config) const {
  HandlerResult result;

  const std::string& method = request.getMethod();
  if (method != "GET" && method != "POST" && method != "DELETE") {
	result.type = HandlerResult::ERROR_PAGE;
	result.error_code = STATUS_NOT_IMPLEMENTED;
	return result;
  }
  // Step 1: Match Location
  const Location *loc = config.matchLocation(request.getPath());
  if (!loc) {
    result.type = HandlerResult::ERROR_PAGE;
    result.error_code = STATUS_NOT_FOUND;
    return result;
  }

  // Step 2: Check redirect
  if (loc->isRedirect()) {
    result.type = HandlerResult::REDIRECT;
    result.redirect_code = loc->getReturnCode();
    result.redirect_url = loc->getReturnTarget();
    return result;
  }

  result.location = loc;
  // Step 3: Check method allowed
  if (!loc->isMethodAllowed(request.getMethod())) {
    result.type = HandlerResult::ERROR_PAGE;
    result.error_code = STATUS_METHOD_NOT_ALLOWED;
    return result;
  }

  // Step 4: Check client_max_body_size
  size_t maxBody = loc->getLocMaxSize() > 0
                       ? loc->getLocMaxSize()
                       : config.getMaxSize();
  if (maxBody > 0 && request.getBody().length() > maxBody) {
    result.type = HandlerResult::ERROR_PAGE;
    result.error_code = STATUS_PAYLOAD_TOO_LARGE;
    return result;
  }

  // Step 5: Handle POST upload specifically
  if (request.getMethod() == "POST" && loc->hasUpload()) {
    std::string locPath = loc->getLocPath();
    std::string reminder = request.getPath();

    if (reminder.find(locPath) == 0) {
      reminder = reminder.substr(locPath.length());
    }

    while (!reminder.empty() && reminder[0] == '/') {
      reminder.erase(0, 1);
    }

    // if the client sends POST to "/upload/", without an specific name
    if (reminder.empty()) {
      result.type = HandlerResult::ERROR_PAGE;
      result.error_code = STATUS_BAD_REQUEST; // Bad request.
      return result;
    }

    std::string uploadDir = loc->getUpload();
    if (!uploadDir.empty() && uploadDir[uploadDir.length() - 1] != '/') {
      uploadDir += "/";
    }

    result.type = HandlerResult::FILE_UPLOAD;
    result.filesystem_path = uploadDir + reminder;
    return result;
  }

  // Step 6: Resolve filesystem path
  std::string fs_path = resolvePath(request.getPath(), *loc, config);
  if (fs_path.empty()) {
    result.type = HandlerResult::ERROR_PAGE;
    result.error_code = STATUS_BAD_REQUEST;
    return result;
  }

  // Step 7: Check stat() and access()
  struct stat st;
  if (stat(fs_path.c_str(), &st) != 0) {
    result.type = HandlerResult::ERROR_PAGE;
    result.error_code = STATUS_NOT_FOUND;
    return result;
  }

  if (access(fs_path.c_str(), R_OK) != 0) {
    result.type = HandlerResult::ERROR_PAGE;
    result.error_code = STATUS_FORBIDDEN;
    return result;
  }

  // Step 8: Handle Directories
  if (S_ISDIR(st.st_mode)) {
	//	 new check added to avoid undefined behavior of DELETE over a directory
	if (request.getMethod() == "DELETE") {
		result.type = HandlerResult::ERROR_PAGE;
		result.error_code = STATUS_FORBIDDEN;
		return result;
	}
    //    a. Check trailing slash (redirect if missing)
    const std::string &reqPath = request.getPath();
    if (!reqPath.empty() && reqPath[reqPath.length() - 1] != '/') {
      result.type = HandlerResult::REDIRECT;
      result.redirect_code = 301;
      result.redirect_url = reqPath + "/";
      return result;
    }
    //    b. Check index file (if exists, return STATIC_FILE)
	std::string indexFile = loc->getLocIndex();
    if (indexFile.empty()) {
		indexFile = config.getIndex();
	}

	if (!indexFile.empty()){
		std::string indexPath = fs_path;
		if (indexPath[indexPath.length() - 1] != '/') {
			indexPath += "/";
		}
		indexPath += indexFile;
    	struct stat index_st;
    	if (stat(indexPath.c_str(), &index_st) == 0 &&
        	S_ISREG(index_st.st_mode)) {
  	    	if (access(indexPath.c_str(), R_OK) == 0) {
				if (request.getMethod() == "POST") {
					result.type = HandlerResult::ERROR_PAGE;
					result.error_code = STATUS_METHOD_NOT_ALLOWED;
					return result;
				}
        		result.type = HandlerResult::STATIC_FILE;
        		result.filesystem_path = indexPath;
        		return result;
   	    	}
  		}
 	}
    //    c. Check autoindex (if on, return DIRECTORY_LISTING)
    if (loc->getAutoindex()) {
      result.type = HandlerResult::DIRECTORY_LISTING;
      result.filesystem_path = fs_path;
      return result;
    }
    //    d. Else return 403
    result.type = HandlerResult::ERROR_PAGE;
    result.error_code = STATUS_FORBIDDEN;
    return result;
  }

  // Step 9: Handle Regular Files
  if (S_ISREG(st.st_mode)) {
    //    a. Check CGI extension match (return CGI_EXECUTE)
    if (loc->isCgi()) {
      size_t extPos = fs_path.rfind(loc->getCgiExt());
      if (extPos != std::string::npos &&
          extPos == fs_path.length() - loc->getCgiExt().length()) {
        result.type = HandlerResult::CGI_EXECUTE;
        result.filesystem_path = fs_path;
        result.cgi_interpreter = loc->getCgiPath();
        result.script_uri = request.getPath();
        return result;
      }
    }
    //    b. Check DELETE method (return STATIC_FILE)
    if (request.getMethod() == "DELETE") {
      result.type = HandlerResult::FILE_DELETE;
      result.filesystem_path = fs_path;
      return result;
    }
    //    c. Check POST method (return 405 - non-upload POSTs are invalid here)
    if (request.getMethod() == "POST") {
      result.type = HandlerResult::ERROR_PAGE;
      result.error_code = STATUS_METHOD_NOT_ALLOWED;
      return result;
    }
    //    d. Else return STATIC_FILE (for GET)
    result.type = HandlerResult::STATIC_FILE;
    result.filesystem_path = fs_path;
    return result;
  }

  result.type = HandlerResult::ERROR_PAGE;
  result.error_code = STATUS_INTERNAL_SERVER_ERROR;
  return result;
}
