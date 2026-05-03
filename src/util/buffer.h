#pragma once
#include <vector>
#include <string>
#include <cstring>

class Buffer {
public:
    Buffer(size_t initial_capacity = 4096);

    void append(const char* data, size_t len);
    void append(const std::string& data);
    
    void consume(size_t len);
    
    [[nodiscard]] const char* data() const noexcept;
    [[nodiscard]] size_t size() const noexcept;
    [[nodiscard]] size_t capacity() const noexcept;
    
    [[nodiscard]] char* write_ptr() noexcept;
    [[nodiscard]] size_t writable_size() const noexcept;
    void add_written(size_t len) noexcept;
    
    void clear() noexcept;

private:
    std::vector<char> buffer_;
    size_t read_pos_;
    size_t write_pos_;
};
