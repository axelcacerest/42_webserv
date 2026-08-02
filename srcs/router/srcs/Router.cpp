#include "Router.hpp"
#include "http.hpp"
#include "StatusCodes.hpp"
#include <cstddef>
#include <sstream>
#include <time.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

std::string Router::resolvePath(const std::string &uri, const Location &loc,
                                const Server &server) {

	// 1. Determine root.
	std::string root = loc.getLocRootDir();

	if (root.empty()) {
		root = server.getRootDir();
	}

	if (root.empty()) {
		root = "./";
	}

	if (!root.empty() && root[0] != '/') {

		char cwd[4096];	
		if (getcwd(cwd, sizeof(cwd)) != NULL) {
			root = std::string(cwd) + "/" + root;
		}
	}

	// 2. Strip the matched location prefix from the URI.
	std::string locPath = loc.getLocPath();
	std::string remainder = uri;

	if (uri.find(locPath) == 0) {
		remainder = uri.substr(locPath.length());
	}
	// 3. Concatenate root + remainder
	std::string rawPath = root + "/" + remainder;
	// 4. Normalize the result and verify it doesn't escape the root (lexical
	// check)
	std::string finalPath = normalizePath(rawPath);
	std::string normalizedRoot = normalizePath(root);

	if (finalPath.compare(0, normalizedRoot.size(), normalizedRoot) != 0) {
		return "";
	}
	if (finalPath.size() > normalizedRoot.size()
		&& finalPath[normalizedRoot.size()] != '/'
		&& normalizedRoot[normalizedRoot.size() - 1] != '/') {
			return "";
	}

	return finalPath;
}
// gets the path_info from the uri and update the uri in the case
// that finds more data after script name: "/cgi-bin/test.py/example"
// if not, the uri maintains the same value: "/cgi-bin/test.py"
std::string Router::splitCgiPathInfo(const std::string &uri, const std::string &cgiExt,
                                     std::string &cleanUri) {
  if (cgiExt.empty()) {
    cleanUri = uri;

	return "";
  }

  size_t pos = 0;
  while (true) {
    pos = uri.find(cgiExt, pos);

	if (pos == std::string::npos) {
      break;
    }

	size_t nextCharPos = pos + cgiExt.length();
	if (nextCharPos == uri.length() || uri[nextCharPos] == '/') {
     
		size_t lastSlash = uri.rfind("/", pos);
    	if (lastSlash != std::string::npos) {
     	   cleanUri = uri.substr(0, nextCharPos);
        
		   if (nextCharPos < uri.size()) {   
			return uri.substr(nextCharPos);
        }
       
		return "";
      }
    }
    pos += 1;
  }
  cleanUri = uri;

  return "";
}

// Finds which registered CGI extension appears in the URI
// Change applied after mutilple cgi extensions available in
// the webserv config file
std::string Router::findCgiExtension(const std::string &uri,
                                     const std::map<std::string, std::string> &cgis) {
  for (std::map<std::string, std::string>::const_iterator it = cgis.begin();
       it != cgis.end(); ++it) {
    const std::string &ext = it->first;
    size_t pos = 0;
    while (true) {
      pos = uri.find(ext, pos);
      if (pos == std::string::npos) {
        break;
      }
      size_t nextCharPos = pos + ext.length();
      if ((nextCharPos == uri.length() || uri[nextCharPos] == '/')
          && uri.rfind("/", pos) != std::string::npos) {
        return ext;
      }
      pos += 1;
    }
  }
  return "";
}

HandlerResult Router::route(const Request &request,
                            const Server &config) {
  HandlerResult result;

  const std::string& method = request.getMethod();
  if (method != "GET" && method != "POST" && method != "DELETE" && method != "HEAD") {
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


  // Step 5: Resolve filesystem path (added check if there are a cgi resquest with PATH_INFO)
  std::string requestUri = request.getPath();
  std::string cleanUri = requestUri;
  std::string cgiPathInfo = "";
  std::map<std::string, std::string> cgis = loc->getCgis();
  std::string cgiExt;

  if (loc->isCgi()) {
    cgiExt = findCgiExtension(requestUri, cgis);
    if (!cgiExt.empty()) {
      cgiPathInfo = splitCgiPathInfo(requestUri, cgiExt, cleanUri);
    }
  }

	// Step 6: Handle POST upload specifically
  if (request.getMethod() == "POST" && loc->hasUpload() && cgiExt.empty()) {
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
			std::ostringstream oss;
			static int upload_counter = 0;
			oss << "upload_" << time(NULL) << "_" << ++upload_counter;
			reminder = oss.str();
	    }

	    std::string uploadDir = loc->getUpload();
	    if (!uploadDir.empty() && uploadDir[uploadDir.length() - 1] != '/') {
	      uploadDir += "/";
	    }

	    result.type = HandlerResult::FILE_UPLOAD;
	    result.filesystem_path = uploadDir + reminder;
		std::string locPathForUri = loc->getLocPath();
		if (locPathForUri[locPathForUri.length() - 1] != '/') {
			locPathForUri += "/";
		}
		result.created_uri = locPathForUri + reminder;

		return result;
	}

  std::string fs_path = resolvePath(cleanUri, *loc, config);
  if (fs_path.empty()) {
    result.type = HandlerResult::ERROR_PAGE;
    result.error_code = STATUS_BAD_REQUEST;

	return result;
  }

  // Step 7: Check stat() and access()
  struct stat st;
  bool exists = (stat(fs_path.c_str(), &st) == 0);
  bool is_dir = exists && S_ISDIR(st.st_mode);

  if (loc->isCgi() && !cgiExt.empty()) {

	size_t extPos = fs_path.rfind(cgiExt);
	if (extPos != std::string::npos && extPos == fs_path.length() - cgiExt.length() && !is_dir) {
		if (!exists) {
			result.type = HandlerResult::ERROR_PAGE;
			result.error_code = STATUS_NOT_FOUND;
			return result;
		}
		if (access(fs_path.c_str(), R_OK) != 0) {
			result.type = HandlerResult::ERROR_PAGE;
			result.error_code = STATUS_FORBIDDEN;
			return result;
		}
	}
		result.type = HandlerResult::CGI_EXECUTE;
		result.filesystem_path = fs_path;
		result.cgi_interpreter = cgis[cgiExt];
		result.script_uri = cleanUri;
		result.path_info = cgiPathInfo;

		return result;
	}
  
  if (!exists) {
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
  if (is_dir) {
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
   	    	} else {
				result.type = HandlerResult::ERROR_PAGE;
				result.error_code = STATUS_FORBIDDEN;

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
    //    d. Else return 404
    result.type = HandlerResult::ERROR_PAGE;
    result.error_code = STATUS_NOT_FOUND;

	return result;
  }

  // Step 9: Handle Regular Files
  if (S_ISREG(st.st_mode)) {
    //    a. Check DELETE method (return STATIC_FILE)
    if (request.getMethod() == "DELETE") {
      result.type = HandlerResult::FILE_DELETE;
      result.filesystem_path = fs_path;

	  return result;
    }
    //    b. Check POST method (return 405 - non-upload POSTs are invalid here)
    if (request.getMethod() == "POST") {
      result.type = HandlerResult::ERROR_PAGE;
      result.error_code = STATUS_METHOD_NOT_ALLOWED;

	  return result;
    }
    //    c. Else return STATIC_FILE (for GET)
    result.type = HandlerResult::STATIC_FILE;
    result.filesystem_path = fs_path;

	return result;
  }

  result.type = HandlerResult::ERROR_PAGE;
  result.error_code = STATUS_INTERNAL_SERVER_ERROR;

  return result;
}
