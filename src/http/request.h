#pragma once
#include <string>
#include <unordered_map>

class Request {
public:
    std::string method;
    std::string uri;
    std::string version;
    std::unordered_map<std::string, std::string> headers;
    std::string body;

    std::string get_header(const std::string& name) const;
    void clear();
    bool keep_alive() const;
};
