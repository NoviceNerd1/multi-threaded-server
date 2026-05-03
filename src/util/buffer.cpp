#include "buffer.h"
#include <algorithm>

Buffer::Buffer(size_t initial_capacity) : buffer_(initial_capacity), read_pos_(0), write_pos_(0) {}

void Buffer::append(const char* data, size_t len) {
    if (writable_size() < len) {
        if (read_pos_ > 0) {
            std::copy(buffer_.begin() + static_cast<ptrdiff_t>(read_pos_), buffer_.begin() + static_cast<ptrdiff_t>(write_pos_), buffer_.begin());
            write_pos_ -= read_pos_;
            read_pos_ = 0;
        }
        if (writable_size() < len) {
            buffer_.resize(write_pos_ + len);
        }
    }
    std::copy(data, data + len, buffer_.begin() + static_cast<ptrdiff_t>(write_pos_));
    write_pos_ += len;
}

void Buffer::append(const std::string& data) {
    append(data.data(), data.size());
}

void Buffer::consume(size_t len) {
    read_pos_ += len;
    if (read_pos_ == write_pos_) {
        read_pos_ = 0;
        write_pos_ = 0;
    }
}

const char* Buffer::data() const noexcept {
    return buffer_.data() + read_pos_;
}

size_t Buffer::size() const noexcept {
    return write_pos_ - read_pos_;
}

size_t Buffer::capacity() const noexcept {
    return buffer_.capacity();
}

char* Buffer::write_ptr() noexcept {
    if (read_pos_ > 0 && writable_size() < 1024) {
        std::copy(buffer_.begin() + static_cast<ptrdiff_t>(read_pos_), buffer_.begin() + static_cast<ptrdiff_t>(write_pos_), buffer_.begin());
        write_pos_ -= read_pos_;
        read_pos_ = 0;
    }
    return buffer_.data() + write_pos_;
}

size_t Buffer::writable_size() const noexcept {
    return buffer_.size() - write_pos_;
}

void Buffer::add_written(size_t len) noexcept {
    write_pos_ += len;
}

void Buffer::clear() noexcept {
    read_pos_ = 0;
    write_pos_ = 0;
}
