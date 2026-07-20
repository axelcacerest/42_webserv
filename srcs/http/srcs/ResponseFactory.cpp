#include "ResponseFactory.hpp"
#include <csignal>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <dirent.h>
#include "Router.hpp"

static std::string escapeHtml(const std::string& str) {
	std::string escaped;
	for (size_t i = 0; i < str.length(); ++i) {
		if (str[i] == '<') {
			escaped += "&lt;";
		} else if (str[i] == '>') {
			escaped += "&gt;";
		} else if (str[i] == '&') {
			escaped += "&amp;";
		} else if (str[i] == '"') {
			escaped += "&quot;";
		} else {
			escaped += str[i];
		}
	}
	return escaped;
}


HttpResponse ResponseFactory::buildErrorResponse(int code, const Server* config) {
    HttpResponse res;
    res.setStatus(code);
    
	if (config != NULL) {
		std::string customPage = config->getErrorPage(code);
		if (!customPage.empty()) {
			if (customPage[0] != '/') {
				customPage = "/" + customPage;
			}
			const Location* loc = config->matchLocation(customPage);
			if (loc != NULL) {
				Router router;
				std::string path = router.resolvePath(customPage, *loc, *config);
				if (!path.empty() && res.setBodyFromFile(path)) {
					res.setHeader("Content-Type", "text/html");
					res.setHeader("Connection", "close");
					return res;
				}
			}
		}
	}

    std::ostringstream body;
    body << "<html><body><h1>" << code << " Error</h1></body></html>";
    
    res.setBody(body.str());
    res.setHeader("Content-Type", "text/html");
    res.setHeader("Connection", "close");
    
    return res;
}

HttpResponse ResponseFactory::buildRedirectResponse(int code, const std::string& url) {
    HttpResponse res;

    res.setStatus(code);
    res.setHeader("Location", url);

    std::ostringstream body;
    body << "<html><body>\n"
         << "<h1>" << code << " Moved</h1>\n"
         << "<p>The document has moved <a href=\"" << url << "\">here</a>.</p>\n"
         << "</body></html>";

    res.setBody(body.str());
    res.setHeader("Content-Type", "text/html");
    
    return res;
}

HttpResponse ResponseFactory::buildFileResponse(const std::string& filepath, const Server* config) {
    HttpResponse res;

    if (!res.setBodyFromFile(filepath)){
        return buildErrorResponse(404, config);
    }

    res.setStatus(200);
    
    return res;
}

HttpResponse ResponseFactory::buildDirectoryListingResponse(const std::string& path, const std::string& uri, const Server* config) {
    HttpResponse res;
    
    DIR* dir = opendir(path.c_str());
    if (!dir) {
        return buildErrorResponse(404, config);
    }

    dirent* entry;
    std::ostringstream html;

    html << "<html><head><title>Index of " << uri << "</title></head><body>\n"
         << "<h1>Index of " << uri << "</h1><hr><pre>\n";

    std::string baseUri = uri;
    if (!baseUri.empty() && baseUri[baseUri.length() - 1] != '/') {
        baseUri += "/";
    }

    std::string filename;
    while ((entry = readdir(dir))) {
        filename = entry->d_name;
		std::string escapedFilename = escapeHtml(filename);
		std::string escapedUri = escapeHtml(baseUri + filename);
        html << "<a href=\"" << escapedUri << "\">" << escapedFilename << "</a>\n";
    }
    closedir(dir);

    res.setStatus(200);
    res.setBody(html.str());
    res.setHeader("Content-Type", "text/html");
    
    return res;
}

HttpResponse ResponseFactory::buildUploadResponse(const std::string& filepath, const std::string& body) {
    HttpResponse res;

    std::ofstream file(filepath.c_str(), std::ios::out | std::ios::binary);
    
    if (!file.is_open()) {
        return ResponseFactory::buildErrorResponse(500);
    }

    file.write(body.c_str(), body.length());
    file.close();

    res.setStatus(201);
    res.setHeader("Content-Type", "text/html");

    std::ostringstream html;

    html << "<html><body><h1>201 Created</h1><p>File successfully uploaded.</p></body></html>";
    res.setBody(html.str());

    return res;
}

HttpResponse ResponseFactory::buildDeleteResponse(const std::string& filepath) {
    HttpResponse res;

	if (::access(filepath.c_str(), W_OK) != 0) {
		return ResponseFactory::buildErrorResponse(403);
	}

	if (::remove(filepath.c_str()) == 0) {
		res.setStatus(204);
		res.setBody("");
		return res;
	} else {
		return ResponseFactory::buildErrorResponse(500);
	}
}