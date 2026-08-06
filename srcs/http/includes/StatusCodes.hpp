#ifndef STATUS_CODES_HPP
#define STATUS_CODES_HPP

#include <map>
#include <string>

enum HttpStatusCode {
    // 2xx Success
    STATUS_OK         = 200,
    STATUS_CREATED    = 201,
    STATUS_NO_CONTENT = 204,

    // 3xx Redirection
    STATUS_MOVED_PERMANENTLY  = 301,
    STATUS_FOUND              = 302,
    STATUS_NOT_MODIFIED       = 304,
    STATUS_MULTIPLE_CHOICES   = 300,
    STATUS_SEE_OTHER          = 303,
    STATUS_USE_PROXY          = 305,
    STATUS_TEMPORARY_REDIRECT = 307,
    STATUS_PERMANENT_REDIRECT = 308,

    // 4xx Client Error
    STATUS_BAD_REQUEST                     = 400,
    STATUS_UNAUTHORIZED                    = 401,
    STATUS_FORBIDDEN                       = 403,
    STATUS_NOT_FOUND                       = 404,
    STATUS_METHOD_NOT_ALLOWED              = 405,
    STATUS_REQUEST_TIMEOUT                 = 408,
    STATUS_LENGTH_REQUIRED                 = 411,
    STATUS_PAYLOAD_TOO_LARGE               = 413,
    STATUS_URI_TOO_LONG                    = 414,
    STATUS_REQUEST_HEADER_FIELDS_TOO_LARGE = 431,

    // 5xx Server Error
    STATUS_INTERNAL_SERVER_ERROR      = 500,
    STATUS_NOT_IMPLEMENTED            = 501,
    STATUS_BAD_GATEWAY                = 502,
    STATUS_SERVICE_UNAVAILABLE        = 503,
    STATUS_GATEWAY_TIMEOUT            = 504,
    STATUS_HTTP_VERSION_NOT_SUPPORTED = 505
};

class StatusCodes {
   private:
    static std::map<int, std::string> _codes;
    static std::map<int, std::string> initCodes();

   public:
    static const std::string& reason(int code);
};

#endif
