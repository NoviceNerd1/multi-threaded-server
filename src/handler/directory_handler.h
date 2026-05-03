#pragma once
#include <string>
#include "../http/response.h"

class DirectoryHandler {
public:
    static void handle(const std::string& fs_path, const std::string& uri, Response& res);
};
