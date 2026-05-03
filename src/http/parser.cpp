#include "parser.h"
#include <cctype>

HttpParser::HttpParser() : state_(ParseState::METHOD_START), content_length_(0), body_read_(0), header_count_(0) {}

void HttpParser::reset() {
    state_ = ParseState::METHOD_START;
    current_header_name_.clear();
    current_header_value_.clear();
    content_length_ = 0;
    body_read_ = 0;
    header_count_ = 0;
}

ParseResult HttpParser::parse(const char* data, size_t len, size_t& parsed_len, Request& req) {
    parsed_len = 0;
    for (size_t i = 0; i < len; ++i) {
        char c = data[i];
        parsed_len++;

        switch (state_) {
            case ParseState::HEADER_CR:
            case ParseState::HEADERS_COMPLETE_CR:
                // These states are skipped via internal state changes
                return ParseResult::ERROR;
            case ParseState::METHOD_START:
                if (!std::isupper(c)) return ParseResult::ERROR;
                req.method += c;
                state_ = ParseState::METHOD;
                break;
            case ParseState::METHOD:
                if (c == ' ') {
                    state_ = ParseState::URI_START;
                } else if (!std::isupper(c)) {
                    return ParseResult::ERROR;
                } else {
                    req.method += c;
                }
                break;
            case ParseState::URI_START:
                if (c == ' ') return ParseResult::ERROR;
                req.uri += c;
                state_ = ParseState::URI;
                break;
            case ParseState::URI:
                if (c == ' ') {
                    state_ = ParseState::VERSION_START;
                } else {
                    req.uri += c;
                    if (req.uri.size() > 8192) return ParseResult::ERROR;
                }
                break;
            case ParseState::VERSION_START:
                if (c == 'H') {
                    req.version += c;
                    state_ = ParseState::VERSION;
                } else {
                    return ParseResult::ERROR;
                }
                break;
            case ParseState::VERSION:
                if (c == '\r') {
                    state_ = ParseState::HEADER_LF;
                } else {
                    req.version += c;
                }
                break;
            case ParseState::HEADER_LF:
                if (c == '\n') {
                    state_ = ParseState::HEADER_NAME_START;
                } else {
                    return ParseResult::ERROR;
                }
                break;
            case ParseState::HEADER_NAME_START:
                if (c == '\r') {
                    state_ = ParseState::HEADERS_COMPLETE_LF;
                } else if (!std::isprint(c)) {
                    return ParseResult::ERROR;
                } else {
                    current_header_name_ += c;
                    state_ = ParseState::HEADER_NAME;
                }
                break;
            case ParseState::HEADER_NAME:
                if (c == ':') {
                    state_ = ParseState::HEADER_VALUE_START;
                } else if (!std::isprint(c)) {
                    return ParseResult::ERROR;
                } else {
                    current_header_name_ += c;
                    if (current_header_name_.size() > 8192) return ParseResult::ERROR;
                }
                break;
            case ParseState::HEADER_VALUE_START:
                if (c == ' ') {
                    // skip space
                } else {
                    current_header_value_ += c;
                    state_ = ParseState::HEADER_VALUE;
                }
                break;
            case ParseState::HEADER_VALUE:
                if (c == '\r') {
                    req.headers[current_header_name_] = current_header_value_;
                    current_header_name_.clear();
                    current_header_value_.clear();
                    header_count_++;
                    if (header_count_ > 100) return ParseResult::ERROR;
                    state_ = ParseState::HEADER_LF;
                } else {
                    current_header_value_ += c;
                    if (current_header_value_.size() > 8192) return ParseResult::ERROR;
                }
                break;
            case ParseState::HEADERS_COMPLETE_LF:
                if (c == '\n') {
                    std::string cl = req.get_header("Content-Length");
                    if (!cl.empty()) {
                        content_length_ = std::stoull(cl);
                        if (content_length_ > 0) {
                            state_ = ParseState::BODY;
                        } else {
                            state_ = ParseState::COMPLETE;
                            return ParseResult::COMPLETE;
                        }
                    } else {
                        state_ = ParseState::COMPLETE;
                        return ParseResult::COMPLETE;
                    }
                } else {
                    return ParseResult::ERROR;
                }
                break;
            case ParseState::BODY:
                req.body += c;
                body_read_++;
                if (body_read_ >= content_length_) {
                    state_ = ParseState::COMPLETE;
                    return ParseResult::COMPLETE;
                }
                break;
            case ParseState::COMPLETE:
                return ParseResult::COMPLETE;
        }
    }
    return state_ == ParseState::COMPLETE ? ParseResult::COMPLETE : ParseResult::NEED_MORE;
}
