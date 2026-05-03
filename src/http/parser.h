#pragma once
#include "request.h"

enum class ParseResult {
    COMPLETE,
    NEED_MORE,
    ERROR
};

enum class ParseState {
    METHOD_START,
    METHOD,
    URI_START,
    URI,
    VERSION_START,
    VERSION,
    HEADER_NAME_START,
    HEADER_NAME,
    HEADER_VALUE_START,
    HEADER_VALUE,
    HEADER_CR,
    HEADER_LF,
    HEADERS_COMPLETE_CR,
    HEADERS_COMPLETE_LF,
    BODY,
    COMPLETE
};

class HttpParser {
public:
    HttpParser();
    [[nodiscard]] ParseResult parse(const char* data, size_t len, size_t& parsed_len, Request& req);
    void reset();

private:
    ParseState state_;
    std::string current_header_name_;
    std::string current_header_value_;
    size_t content_length_;
    size_t body_read_;
    size_t header_count_;
};
