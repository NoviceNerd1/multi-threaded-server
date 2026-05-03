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
    
    const char* data() const;
    size_t size() const;
    size_t capacity() const;
    
    char* write_ptr();
    size_t writable_size() const;
    void add_written(size_t len);
    
    void clear();

private:
    std::vector<char> buffer_;
    size_t read_pos_;
    size_t write_pos_;
};
