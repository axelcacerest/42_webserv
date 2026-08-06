#ifndef RESPONSE_FACTORY_HPP
#define RESPONSE_FACTORY_HPP

#include <sys/wait.h>

#include "HttpResponse.hpp"
#include "HttpUtils.hpp"
#include "Server.hpp"

class Server;

class ResponseFactory {
   public:
    static HttpResponse buildErrorResponse(
        int code, const std::string& customPagePath = "");
    static HttpResponse buildRedirectResponse(int code, const std::string& url);
    static HttpResponse buildFileResponse(const std::string& filepath);
    static HttpResponse buildDirectoryListingResponse(const std::string& path,
                                                      const std::string& uri);
    static HttpResponse buildUploadResponse(const std::string& filepath,
                                            const std::string& body,
                                            const std::string& location);
    static HttpResponse buildDeleteResponse(const std::string& filepath);
};

#endif
