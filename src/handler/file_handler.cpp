#include "file_handler.h"
#include "directory_handler.h"
#include "error_handler.h"
#include "../http/mime_types.h"
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <iostream>
#include "../server/metrics.h"
#include "../util/stat_cache.h"

FileHandler::FileHandler(const Config& config) : config_(config) {}

std::string FileHandler::sanitize_path(const std::string& uri) {
    std::string path = uri;
    // Basic sanitization
    size_t pos = path.find("?");
    if (pos != std::string::npos) {
        path = path.substr(0, pos);
    }
    pos = path.find("#");
    if (pos != std::string::npos) {
        path = path.substr(0, pos);
    }
    
    // Prevent directory traversal
    if (path.find("..") != std::string::npos) {
        return "";
    }
    
    if (path.empty() || path[0] != '/') {
        path = "/" + path;
    }
    
    return config_.root_dir + path;
}

bool FileHandler::handle(const Request& req, Response& res) {
    if (req.uri == "/metrics") {
        res.set_status(200);
        res.set_header("Content-Type", "text/plain");
        res.set_body(Metrics::get_prometheus_metrics());
        return true;
    }
    
    std::string path = sanitize_path(req.uri);
    
    if (path.empty()) {
        ErrorHandler::handle(403, res);
        return true;
    }

    struct stat st;
    if (!StatCache::get_instance().get_stat(path, st)) {
        ErrorHandler::handle(404, res);
        return true;
    }

    if (S_ISDIR(st.st_mode)) {
        if (path.back() != '/') {
            res.set_status(301, "Moved Permanently");
            res.set_header("Location", req.uri + "/");
            return true;
        }
        
        std::string index_path = path + "index.html";
        if (stat(index_path.c_str(), &st) == 0 && S_ISREG(st.st_mode)) {
            path = index_path;
        } else if (config_.enable_directory_listing) {
            DirectoryHandler::handle(path, req.uri, res);
            return true;
        } else {
            ErrorHandler::handle(403, res);
            return true;
        }
    }

    if (!S_ISREG(st.st_mode)) {
        ErrorHandler::handle(403, res);
        return true;
    }

    int fd = open(path.c_str(), O_RDONLY);
    if (fd < 0) {
        ErrorHandler::handle(403, res);
        return true;
    }

    size_t dot_pos = path.find_last_of('.');
    std::string ext = "";
    if (dot_pos != std::string::npos) {
        ext = path.substr(dot_pos);
    }

    res.set_status(200);
    res.set_header("Content-Type", MimeTypes::get_type(ext));
    res.set_body_file(fd, static_cast<size_t>(st.st_size));

    return true;
}
