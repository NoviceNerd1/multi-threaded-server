#include "request.h"
#include <algorithm>

std::string Request::get_header(const std::string& name) const {
    auto it = headers.find(name);
    if (it != headers.end()) {
        return it->second;
    }
    return "";
}

void Request::clear() {
    method.clear();
    uri.clear();
    version.clear();
    headers.clear();
    body.clear();
}

bool Request::keep_alive() const noexcept {
    std::string conn = get_header("Connection");
    if (conn == "keep-alive") {
        return true;
    }
    if (version == "HTTP/1.1" && conn != "close") {
        return true;
    }
    return false;
}
