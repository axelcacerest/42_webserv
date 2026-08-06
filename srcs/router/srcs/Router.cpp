#include "Router.hpp"

#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <cstddef>
#include <sstream>
#include <string>
#include <vector>

#include "StatusCodes.hpp"
#include "http.hpp"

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

    // 2. Strip the matched location prefix from the URI.
    std::string locPath   = loc.getLocPath();
    std::string remainder = uri;

    if (uri.find(locPath) == 0) {
        remainder = uri.substr(locPath.length());
    }
    // 3. Concatenate root + remainder
    std::string rawPath = root + "/" + remainder;
    // 4. Normalize the result and verify it doesn't escape the root (lexical
    // check)
    std::string finalPath      = normalizePath(rawPath);
    std::string normalizedRoot = normalizePath(root);

    if (finalPath.compare(0, normalizedRoot.size(), normalizedRoot) != 0) {
        return "";
    }
    if (finalPath.size() > normalizedRoot.size() &&
        finalPath[normalizedRoot.size()] != '/' &&
        normalizedRoot[normalizedRoot.size() - 1] != '/') {
        return "";
    }

    return finalPath;
}
bool Router::findCgiScript(const std::string                        &uri,
                           const std::map<std::string, std::string> &cgis,
                           const Location &loc, const Server &server,
                           std::string &cgiExt, std::string &cleanUri,
                           std::string &pathInfo) {
    std::string fallbackExt;
    std::string fallbackUri;
    std::string fallbackPathInfo;
    size_t      searchPos = 0;

    while (searchPos < uri.length()) {
        size_t      candidatePos = std::string::npos;
        std::string candidateExt;

        for (std::map<std::string, std::string>::const_iterator it =
                 cgis.begin();
             it != cgis.end(); ++it) {
            size_t pos = uri.find(it->first, searchPos);
            while (pos != std::string::npos) {
                size_t end = pos + it->first.length();
                if (end == uri.length() || uri[end] == '/') {
                    if (candidatePos == std::string::npos ||
                        pos < candidatePos ||
                        (pos == candidatePos &&
                         it->first.length() > candidateExt.length())) {
                        candidatePos = pos;
                        candidateExt = it->first;
                    }
                    break;
                }
                pos = uri.find(it->first, pos + 1);
            }
        }

        if (candidatePos == std::string::npos) {
            break;
        }

        size_t      candidateEnd      = candidatePos + candidateExt.length();
        std::string candidateUri      = uri.substr(0, candidateEnd);
        std::string candidatePathInfo = uri.substr(candidateEnd);
        std::string candidatePath     = resolvePath(candidateUri, loc, server);
        struct stat candidateStat;

        if (!candidatePath.empty() &&
            stat(candidatePath.c_str(), &candidateStat) == 0) {
            if (S_ISREG(candidateStat.st_mode)) {
                cgiExt   = candidateExt;
                cleanUri = candidateUri;
                pathInfo = candidatePathInfo;
                return true;
            }
        } else if (!candidatePath.empty() && fallbackExt.empty()) {
            fallbackExt      = candidateExt;
            fallbackUri      = candidateUri;
            fallbackPathInfo = candidatePathInfo;
        }

        searchPos = candidateEnd;
    }

    if (!fallbackExt.empty()) {
        cgiExt   = fallbackExt;
        cleanUri = fallbackUri;
        pathInfo = fallbackPathInfo;
        return true;
    }

    cgiExt.clear();
    cleanUri = uri;
    pathInfo.clear();
    return false;
}

HandlerResult Router::route(const Request &request, const Server &config) {
    HandlerResult result;

    const std::string &method = request.getMethod();
    if (method != "GET" && method != "POST" && method != "DELETE" &&
        method != "HEAD") {
        result.type       = HandlerResult::ERROR_PAGE;
        result.error_code = STATUS_NOT_IMPLEMENTED;
        return result;
    }
    // Step 1: Match Location
    const Location *loc = config.matchLocation(request.getPath());
    if (!loc) {
        result.type       = HandlerResult::ERROR_PAGE;
        result.error_code = STATUS_NOT_FOUND;

        return result;
    }

    // Step 2: Check redirect
    if (loc->isRedirect()) {
        result.type          = HandlerResult::REDIRECT;
        result.redirect_code = loc->getReturnCode();
        result.redirect_url  = loc->getReturnTarget();

        return result;
    }

    result.location = loc;
    // Step 3: Check method allowed
    if (!loc->isMethodAllowed(request.getMethod())) {
        result.type       = HandlerResult::ERROR_PAGE;
        result.error_code = STATUS_METHOD_NOT_ALLOWED;

        return result;
    }

    // Step 4: Check client_max_body_size
    size_t maxBody =
        loc->getLocMaxSize() > 0 ? loc->getLocMaxSize() : config.getMaxSize();
    if (maxBody > 0 && request.getBody().length() > maxBody) {
        result.type       = HandlerResult::ERROR_PAGE;
        result.error_code = STATUS_PAYLOAD_TOO_LARGE;

        return result;
    }

    // Step 5: Resolve filesystem path (added check if there are a cgi resquest
    // with PATH_INFO)
    std::string                        requestUri  = request.getPath();
    std::string                        cleanUri    = requestUri;
    std::string                        cgiPathInfo = "";
    std::map<std::string, std::string> cgis        = loc->getCgis();
    std::string                        cgiExt;

    if (loc->isCgi()) {
        findCgiScript(requestUri, cgis, *loc, config, cgiExt, cleanUri,
                      cgiPathInfo);
    }

    // Step 6: Handle POST upload specifically
    if (request.getMethod() == "POST" && loc->hasUpload() && cgiExt.empty()) {
        std::string locPath  = loc->getLocPath();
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
            static int         upload_counter = 0;
            oss << "upload_" << time(NULL) << "_" << ++upload_counter;
            reminder = oss.str();
        }

        std::string uploadDir = loc->getUpload();
        if (!uploadDir.empty() && uploadDir[uploadDir.length() - 1] != '/') {
            uploadDir += "/";
        }

        result.type               = HandlerResult::FILE_UPLOAD;
        result.filesystem_path    = uploadDir + reminder;
        std::string locPathForUri = loc->getLocPath();
        if (locPathForUri[locPathForUri.length() - 1] != '/') {
            locPathForUri += "/";
        }
        result.created_uri = locPathForUri + reminder;

        return result;
    }

    std::string fs_path = resolvePath(cleanUri, *loc, config);
    if (fs_path.empty()) {
        result.type       = HandlerResult::ERROR_PAGE;
        result.error_code = STATUS_BAD_REQUEST;

        return result;
    }

    struct stat st;
    bool        exists = (stat(fs_path.c_str(), &st) == 0);
    bool        is_dir = exists && S_ISDIR(st.st_mode);

    if (loc->isCgi() && !cgiExt.empty()) {
        bool endsWithExt = fs_path.size() >= cgiExt.size() &&
                           fs_path.compare(fs_path.size() - cgiExt.size(),
                                           cgiExt.size(), cgiExt) == 0;
        if (endsWithExt) {
            if (is_dir) {
                result.type       = HandlerResult::ERROR_PAGE;
                result.error_code = STATUS_NOT_FOUND;
                return result;
            }
            result.type            = HandlerResult::CGI_EXECUTE;
            result.filesystem_path = fs_path;
            result.cgi_interpreter = cgis[cgiExt];
            result.script_uri      = cleanUri;
            result.path_info       = cgiPathInfo;
            return result;
        }
    }

    if (!exists) {
        result.type       = HandlerResult::ERROR_PAGE;
        result.error_code = STATUS_NOT_FOUND;

        return result;
    }

    if (access(fs_path.c_str(), R_OK) != 0) {
        result.type       = HandlerResult::ERROR_PAGE;
        result.error_code = STATUS_FORBIDDEN;

        return result;
    }

    // Step 8: Handle Directories
    if (is_dir) {
        //	 new check added to avoid undefined behavior of DELETE over a
        //directory
        if (request.getMethod() == "DELETE") {
            result.type       = HandlerResult::ERROR_PAGE;
            result.error_code = STATUS_FORBIDDEN;

            return result;
        }
        //    a. Check trailing slash (redirect if missing)
        const std::string &reqPath = request.getPath();
        if (!reqPath.empty() && reqPath[reqPath.length() - 1] != '/') {
            result.type          = HandlerResult::REDIRECT;
            result.redirect_code = 301;
            result.redirect_url  = reqPath + "/";

            return result;
        }
        //    b. Check index file (if exists, return STATIC_FILE)
        std::string indexFile = loc->getLocIndex();
        if (indexFile.empty()) {
            indexFile = config.getIndex();
        }

        if (!indexFile.empty()) {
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
                        result.type       = HandlerResult::ERROR_PAGE;
                        result.error_code = STATUS_METHOD_NOT_ALLOWED;

                        return result;
                    }
                    result.type            = HandlerResult::STATIC_FILE;
                    result.filesystem_path = indexPath;

                    return result;
                } else {
                    result.type       = HandlerResult::ERROR_PAGE;
                    result.error_code = STATUS_FORBIDDEN;

                    return result;
                }
            }
        }
        //    c. Check autoindex (if on, return DIRECTORY_LISTING)
        if (loc->getAutoindex()) {
            result.type            = HandlerResult::DIRECTORY_LISTING;
            result.filesystem_path = fs_path;

            return result;
        }
        //    d. Else return 404
        result.type       = HandlerResult::ERROR_PAGE;
        result.error_code = STATUS_NOT_FOUND;

        return result;
    }

    // Step 9: Handle Regular Files
    if (S_ISREG(st.st_mode)) {
        //    a. Check DELETE method (return STATIC_FILE)
        if (request.getMethod() == "DELETE") {
            result.type            = HandlerResult::FILE_DELETE;
            result.filesystem_path = fs_path;

            return result;
        }
        //    b. Check POST method (return 405 - non-upload POSTs are invalid
        //    here)
        if (request.getMethod() == "POST") {
            result.type       = HandlerResult::ERROR_PAGE;
            result.error_code = STATUS_METHOD_NOT_ALLOWED;

            return result;
        }
        //    c. Else return STATIC_FILE (for GET)
        result.type            = HandlerResult::STATIC_FILE;
        result.filesystem_path = fs_path;

        return result;
    }

    result.type       = HandlerResult::ERROR_PAGE;
    result.error_code = STATUS_INTERNAL_SERVER_ERROR;

    return result;
}
