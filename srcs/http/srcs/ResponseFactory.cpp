#include "ResponseFactory.hpp"

#include <dirent.h>
#include <sys/stat.h>

#include <algorithm>
#include <csignal>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>

#include "StatusCodes.hpp"

HttpResponse ResponseFactory::buildErrorResponse(
    int code, const std::string& customPagePath) {
    HttpResponse res;
    res.setStatus(code);

    if (!customPagePath.empty()) {
        if (res.setBodyFromFile(customPagePath)) {
            res.setHeader("Content-Type", "text/html");
            return res;
        }
    }

    std::ostringstream body;
    body << "<html><body><h1>" << code << " Error</h1></body></html>";

    res.setBody(body.str());
    res.setHeader("Content-Type", "text/html");

    return res;
}

HttpResponse ResponseFactory::buildRedirectResponse(int                code,
                                                    const std::string& url) {
    HttpResponse res;

    res.setStatus(code);
    res.setHeader("Location", url);

    std::ostringstream body;
    body << "<html><body>\n"
         << "<h1>" << code << " Moved</h1>\n"
         << "<p>The document has moved <a href=\"" << url
         << "\">here</a>.</p>\n"
         << "</body></html>";

    res.setBody(body.str());
    res.setHeader("Content-Type", "text/html");

    return res;
}

HttpResponse ResponseFactory::buildFileResponse(const std::string& filepath) {
    HttpResponse res;

    if (!res.setBodyFromFile(filepath)) {
        res.setStatus(STATUS_NOT_FOUND);
        return res;
    }

    res.setStatus(STATUS_OK);

    return res;
}

HttpResponse ResponseFactory::buildDirectoryListingResponse(
    const std::string& path, const std::string& uri) {
    HttpResponse res;

    DIR* dir = opendir(path.c_str());
    if (!dir) {
        res.setStatus(STATUS_NOT_FOUND);
        return res;
    }

    dirent*            entry;
    std::ostringstream html;

    html << "<html><head><title>Index of " << uri << "</title></head><body>\n"
         << "<h1>Index of " << uri << "</h1><hr><pre>\n";

    std::string baseUri = uri;
    if (!baseUri.empty() && baseUri[baseUri.length() - 1] != '/') {
        baseUri += "/";
    }

    std::vector<std::string> entries;
    while ((entry = readdir(dir))) {
        std::string filename = entry->d_name;
        if (filename == ".") {
            continue;
        }
        struct stat st;
        if (stat((path + "/" + filename).c_str(), &st) == 0 &&
            S_ISDIR(st.st_mode)) {
            filename += "/";
        }
        entries.push_back(filename);
    }

    std::sort(entries.begin(), entries.end());
    for (size_t i = 0; i < entries.size(); ++i) {
        std::string filename = entries[i];
        if (filename == "../") {
            html << "<a href=\"../\">../</a>\n";
        } else {
            std::string escapedFilename = HttpUtils::escapeHtml(filename);
            std::string escapedUri = HttpUtils::escapeHtml(baseUri + filename);
            html << "<a href=\"" << escapedUri << "\">" << escapedFilename
                 << "</a>\n";
        }
    }

    closedir(dir);

    res.setStatus(STATUS_OK);
    res.setBody(html.str());
    res.setHeader("Content-Type", "text/html");

    return res;
}

HttpResponse ResponseFactory::buildUploadResponse(const std::string& filepath,
                                                  const std::string& body,
                                                  const std::string& location) {
    HttpResponse res;

    std::ofstream file(filepath.c_str(), std::ios::out | std::ios::binary);

    if (!file.is_open()) {
        return ResponseFactory::buildErrorResponse(
            STATUS_INTERNAL_SERVER_ERROR);
    }

    file.write(body.c_str(), body.length());
    file.close();

    res.setStatus(STATUS_CREATED);
    res.setHeader("Location", location);
    res.setHeader("Content-Type", "text/html");
    std::ostringstream html;

    html << "<html><body><h1>201 Created</h1><p>File successfully "
            "uploaded.</p></body></html>";
    res.setBody(html.str());

    return res;
}

HttpResponse ResponseFactory::buildDeleteResponse(const std::string& filepath) {
    HttpResponse res;

    if (::access(filepath.c_str(), W_OK) != 0) {
        return ResponseFactory::buildErrorResponse(STATUS_FORBIDDEN);
    }

    if (::remove(filepath.c_str()) == 0) {
        res.setStatus(STATUS_NO_CONTENT);
        res.setBody("");
        return res;
    } else {
        return ResponseFactory::buildErrorResponse(
            STATUS_INTERNAL_SERVER_ERROR);
    }
}