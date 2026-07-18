#ifndef RESPONSE_FACTORY_HPP
#define RESPONSE_FACTORY_HPP

#include "HttpResponse.hpp"
#include "Server.hpp"
#include <sys/wait.h>

class Server;

class ResponseFactory {
public:
    static HttpResponse buildErrorResponse(int code, const Server* config = NULL);
    static HttpResponse buildRedirectResponse(int code, const std::string& url);
    static HttpResponse buildFileResponse(const std::string& filepath, const Server* = NULL);
    static HttpResponse buildDirectoryListingResponse(const std::string& path, const std::string& uri, const Server* = NULL);
    static HttpResponse buildUploadResponse(const std::string& filepath, const std::string& body);
    static HttpResponse buildDeleteResponse(const std::string& filepath);
};

#endif
