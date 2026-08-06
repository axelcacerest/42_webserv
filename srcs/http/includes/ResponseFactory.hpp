#ifndef RESPONSE_FACTORY_HPP
#define RESPONSE_FACTORY_HPP

#include "HttpResponse.hpp"
#include "Server.hpp"
#include "HttpUtils.hpp"
#include "SpillManager.hpp"
#include <sys/wait.h>

class Server;

class ResponseFactory {
public:
    static HttpResponse buildErrorResponse(int code, const std::string& customPagePath = "");
    static HttpResponse buildRedirectResponse(int code, const std::string& url);
    static HttpResponse buildFileResponse(const std::string& filepath);
    static HttpResponse buildDirectoryListingResponse(const std::string& path, const std::string& uri);
    static HttpResponse buildUploadResponse(const std::string& filepath, const SpillManager& body, const std::string& location);
    static HttpResponse buildDeleteResponse(const std::string& filepath);
};

#endif
