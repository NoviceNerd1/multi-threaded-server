#pragma once
#include <string>
#include <unordered_map>
#include "../util/buffer.h"

class Response {
public:
    Response();
    
    void set_status(int code, const std::string& msg = "");
    void set_header(const std::string& name, const std::string& value);
    void set_body(const std::string& body);
    void set_body_file(int fd, size_t size);
    
    void serialize(Buffer& buffer);
    void clear();
    
    [[nodiscard]] int get_fd() const noexcept { return fd_; }
    [[nodiscard]] size_t get_file_size() const noexcept { return file_size_; }
    [[nodiscard]] bool has_file() const noexcept { return fd_ != -1; }

private:
    int status_code_;
    std::string status_msg_;
    std::unordered_map<std::string, std::string> headers_;
    std::string body_;
    int fd_;
    size_t file_size_;
};
