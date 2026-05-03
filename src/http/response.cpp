#include "response.h"
#include "mime_types.h"
#include "../server/metrics.h"
#include <unistd.h>

Response::Response() : status_code_(200), status_msg_("OK"), fd_(-1), file_size_(0) {}

void Response::set_status(int status, const std::string& message) {
    status_code_ = status;
    status_msg_ = message;
    if (status_code_ >= 400) {
        Metrics::total_errors++;
    }
    if (status_msg_.empty()) {
        if (status_code_ == 200) status_msg_ = "OK";
        else if (status_code_ == 400) status_msg_ = "Bad Request";
        else if (status_code_ == 403) status_msg_ = "Forbidden";
        else if (status_code_ == 404) status_msg_ = "Not Found";
        else if (status_code_ == 500) status_msg_ = "Internal Server Error";
    }
}

void Response::set_header(const std::string& name, const std::string& value) {
    headers_[name] = value;
}

void Response::set_body(const std::string& body) {
    body_ = body;
    set_header("Content-Length", std::to_string(body_.size()));
}

void Response::set_body_file(int fd, size_t size) {
    fd_ = fd;
    file_size_ = size;
    set_header("Content-Length", std::to_string(size));
}

void Response::serialize(Buffer& buffer) {
    std::string line = "HTTP/1.1 " + std::to_string(status_code_) + " " + status_msg_ + "\r\n";
    buffer.append(line);
    
    for (const auto& kv : headers_) {
        buffer.append(kv.first + ": " + kv.second + "\r\n");
    }
    
    buffer.append("\r\n");
    
    if (!body_.empty()) {
        buffer.append(body_);
    }
}

void Response::clear() {
    status_code_ = 200;
    status_msg_ = "OK";
    headers_.clear();
    body_.clear();
    if (fd_ != -1) {
        close(fd_);
        fd_ = -1;
    }
    file_size_ = 0;
}
