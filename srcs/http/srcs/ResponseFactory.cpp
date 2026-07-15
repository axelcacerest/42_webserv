#include "../includes/ResponseFactory.hpp"
#include <csignal>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <dirent.h>

HttpResponse ResponseFactory::buildErrorResponse(int code) {
    HttpResponse res;
    res.setStatus(code);
    
    // TODO: Later, check the ServerBlock configuration to see if there's a custom error page.
    // For now, we generate a basic HTML error page dynamically.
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

HttpResponse ResponseFactory::buildFileResponse(const std::string& filepath) {
    HttpResponse res;

    if (!res.setBodyFromFile(filepath)){
        return buildErrorResponse(404);
    }

    res.setStatus(200);
    
    return res;
}

HttpResponse ResponseFactory::buildDirectoryListingResponse(const std::string& path, const std::string& uri) {
    HttpResponse res;
    
    DIR* dir = opendir(path.c_str());
    if (!dir) {
        return buildErrorResponse(404);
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
        html << "<a href=\"" << baseUri << filename << "\">" << filename << "</a>\n";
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

    res.setStatus(200);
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

	pid_t pid = fork();
	if (pid < 0) {
		return ResponseFactory::buildErrorResponse(500);
	} else if (pid == 0) {
		char* args[] = {
			(char*)"/bin/rm", (char*) "-f", (char*)filepath.c_str(), NULL
		};
		::execve("/bin/rm", args, NULL);
		exit(1);
	} else {
		int status;
		waitpid(pid, &status, 0);
		if (WIFEXITED(status) && WEXITSTATUS(status) == 0){
			res.setStatus(204);
			res.setBody("");
			return res;
		} else {
			return ResponseFactory::buildErrorResponse(500);
		}
	}
}