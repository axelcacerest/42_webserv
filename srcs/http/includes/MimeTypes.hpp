#ifndef MIME_TYPES_HPP
#define MIME_TYPES_HPP

#include <map>
#include <string>

#include "HttpUtils.hpp"

class MimeTypes {
   private:
    static std::map<std::string, std::string> _types;
    static std::map<std::string, std::string> initTypes();

   public:
    static const std::string& byExtension(const std::string& filename);
};

#endif
