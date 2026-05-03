#pragma once
#include "../http/request.h"
#include "../http/response.h"
#include "../util/config.h"

class FileHandler {
public:
    FileHandler(const Config& config);
    bool handle(const Request& req, Response& res);

private:
    std::string sanitize_path(const std::string& uri);
    Config config_;
};
