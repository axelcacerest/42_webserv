#ifndef MIME_TYPES_HPP
#define MIME_TYPES_HPP

#include <string>
#include <map>

class MimeTypes {
private:
    static std::map<std::string, std::string> _types;
    static std::map<std::string, std::string> initTypes();

public:
    // Returns the MIME type based on the file extension (e.g. ".html" -> "text/html")
    // If unknown or no extension, returns "application/octet-stream"
    static const std::string& byExtension(const std::string& filename);
};

#endif
