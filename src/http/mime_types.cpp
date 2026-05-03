#include "mime_types.h"
#include <unordered_map>

static const std::unordered_map<std::string, std::string> MIME_MAP = {
    {".html", "text/html"},
    {".htm", "text/html"},
    {".css", "text/css"},
    {".js", "application/javascript"},
    {".json", "application/json"},
    {".jpg", "image/jpeg"},
    {".jpeg", "image/jpeg"},
    {".png", "image/png"},
    {".gif", "image/gif"},
    {".svg", "image/svg+xml"},
    {".ico", "image/x-icon"},
    {".txt", "text/plain"},
    {".bin", "application/octet-stream"}
};

std::string MimeTypes::get_type(const std::string& ext) {
    auto it = MIME_MAP.find(ext);
    if (it != MIME_MAP.end()) {
        return it->second;
    }
    return "application/octet-stream";
}
