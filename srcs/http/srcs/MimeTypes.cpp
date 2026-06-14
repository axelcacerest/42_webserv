#include "../includes/MimeTypes.hpp"

std::map<std::string, std::string> MimeTypes::_types = MimeTypes::initTypes();

std::map<std::string, std::string> MimeTypes::initTypes() {
    std::map<std::string, std::string> t;
    t[".html"] = "text/html";
    t[".css"]  = "text/css";
    // TODO: Add all the other required types here! (.js, .png, .jpg, .json, etc.)
    return t;
}

const std::string& MimeTypes::byExtension(const std::string& filename) {
    static const std::string defaultType = "application/octet-stream";
    
    // TODO: 1. Find the last '.' in the filename
    // TODO: 2. Extract the extension (e.g. ".html")
    // TODO: 3. Convert the extension to lowercase (so ".PNG" matches ".png")
    // TODO: 4. Look it up in _types
    // TODO: 5. Return the type if found, else return defaultType
    // Be careful with edge cases (no dot, dot is the first character like ".bashrc")
    
    return defaultType;
}
