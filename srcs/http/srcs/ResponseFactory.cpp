#include "../includes/ResponseFactory.hpp"
#include <sstream>

HttpResponse ResponseFactory::buildErrorResponse(int code) {
    HttpResponse res;
    res.setStatus(code);
    
    // TODO: Later, check the ServerBlock configuration to see if there's a custom error page.
    // For now, we generate a basic HTML error page dynamically.
    std::ostringstream body;
    body << "<html><body><h1>" << code << " Error</h1></body></html>";
    
    res.setBody(body.str());
    res.setHeader("Content-Type", "text/html");
    
    return res;
}

HttpResponse ResponseFactory::buildRedirectResponse(int code, const std::string& url) {
    HttpResponse res;
    // TODO: Set status (301 or 302)
    // TODO: Set the "Location" header to the URL
    // TODO: Set a small HTML body explaining the redirect
    return res;
}

HttpResponse ResponseFactory::buildFileResponse(const std::string& filepath) {
    HttpResponse res;
    // TODO: Attempt to read the file using setBodyFromFile
    // TODO: If it fails, maybe return a 404 or 403 error response using buildErrorResponse!
    // TODO: If it succeeds, return the 200 OK response
    return res;
}

HttpResponse ResponseFactory::buildDirectoryListingResponse(const std::string& path, const std::string& uri) {
    HttpResponse res;
    res.setStatus(200);
    res.setHeader("Content-Type", "text/html");
    
    // TODO: Open the directory using opendir/readdir (from <dirent.h>)
    // TODO: Iterate over the directory contents and build an HTML list of links.
    // Hint: <a href="uri/filename">filename</a>
    
    return res;
}
