#ifndef RESPONSE_FACTORY_HPP
#define RESPONSE_FACTORY_HPP

#include "HttpResponse.hpp"

// Forward declaration of ServerBlock (Config module)
// For now, we will treat it as a void* or just omit it until Module 02 is ready.
// class ServerBlock;

class ResponseFactory {
public:
    // Builds an error response (e.g., 404, 500)
    // Eventually, this will take the ServerBlock to check for custom error pages.
    static HttpResponse buildErrorResponse(int code);

    // Builds a 301/302 Redirect response
    static HttpResponse buildRedirectResponse(int code, const std::string& url);

    // Builds a standard 200 OK file response
    static HttpResponse buildFileResponse(const std::string& filepath);

    // Builds an autoindex directory listing HTML page
    static HttpResponse buildDirectoryListingResponse(const std::string& path, const std::string& uri);
};

#endif
