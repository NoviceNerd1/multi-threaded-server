#pragma once
#include "../http/request.h"
#include "../http/response.h"
#include "../util/config.h"

class FileHandler {
public:
    explicit FileHandler(const Config& config);
    [[nodiscard]] bool handle(const Request& req, Response& res);

private:
    [[nodiscard]] std::string sanitize_path(const std::string& uri);
    Config config_;
};
