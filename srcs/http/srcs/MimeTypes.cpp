#include "../includes/MimeTypes.hpp"
#include <cctype>

std::map<std::string, std::string> MimeTypes::_types = MimeTypes::initTypes();

std::map<std::string, std::string> MimeTypes::initTypes() {
    std::map<std::string, std::string> t;
    // Text
    t[".html"] = "text/html";
    t[".htm"]  = "text/html";
    t[".css"]  = "text/css";
    t[".txt"]  = "text/plain";
    t[".csv"]  = "text/csv";
    // application / logic
    t[".js"]   = "application/javascript";
    t[".json"] = "application/json";
    t[".xml"]  = "application/xml";
    t[".pdf"]  = "application/pdf";
    // Images
    t[".png"]  = "image/png";
    t[".jpg"]  = "image/jpeg";
    t[".jpeg"] = "image/jpeg";
    t[".gif"]  = "image/gif";
    t[".ico"]  = "image/x-icon";
    t[".svg"]  = "image/svg+xml";
    return t;
}

const std::string& MimeTypes::byExtension(const std::string& filename) {
    static const std::string defaultType = "application/octet-stream";
    
    size_t dotPos = filename.find_last_of('.');
    
    if (dotPos == std::string::npos || dotPos == 0) {
        return defaultType;
    }
    
    std::string ext = filename.substr(dotPos);
    
    for (size_t i = 0; i < ext.length(); ++i) {
        ext[i] = std::tolower(ext[i]);
    }
    
    std::map<std::string, std::string>::const_iterator it = _types.find(ext);
    if (it != _types.end()) {
        return it->second;
    }
    
    return defaultType;
}

