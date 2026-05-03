#pragma once
#include <string>

struct Config {
    int port = 8080;
    std::string root_dir = "./www";
    int num_threads = 4;
    int max_connections = 10000;
    bool enable_keepalive = true;
    bool enable_directory_listing = true;
    int keepalive_timeout_ms = 30000;
    std::string log_file = ""; // empty means stdout
    
    [[nodiscard]] static Config parse(int argc, char* argv[]);
};
