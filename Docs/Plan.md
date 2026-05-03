# LOCAL DEVELOPMENT PLAN — MULTITHREADED HTTP WEB SERVER
## Zero-Cost, Pure Local Development (No Cloud, No Deployment)

---

## 1. PROBLEM DEFINITION (LOCAL FOCUS)

**System purpose:** Build a production-quality HTTP/1.1 static file server entirely on local hardware using free tools, with no cloud dependencies or deployment costs.

**Real-world use case:** Learning production C++ systems design, portfolio project, local development environment, embedded systems UI, or staging server before cloud deployment.

**Constraints (local development):**
- Development machine: Existing laptop/desktop (already owned — $0)
- No cloud services required
- All tools free and open source
- Can be deployed later to $0 cloud (Oracle Free Tier) when ready

**Technical constraints (same as original):**
- Connection latency: <10ms p99 (on localhost or LAN)
- Throughput: 10,000+ concurrent connections (C10K)
- Memory: 2-4GB RAM (typical developer machine)
- File system I/O: local SSD/NVMe

---

## 2. REQUIREMENTS (LOCAL ADAPTED)

**Functional (unchanged from original):**
- HTTP/1.1 GET/HEAD, static files, keep-alive, logging
- All features from original design retained

**Non-functional (local-achievable):**
- Latency: p99 <2ms on localhost (faster than cloud)
- Throughput: 50,000+ req/sec on modern laptop (better than cloud)
- Availability: N/A (development, not production SLA)
- All targets achievable on local hardware

**Local advantage:** No network latency, faster file I/O (NVMe), unlimited bandwidth (loopback)

---

## 3. WORKLOAD CHARACTERIZATION (LOCAL BENCHMARKING)

**Local testing patterns:**
- Loopback interface (127.0.0.1) — zero network latency
- RAM disk for static files (eliminate disk I/O bottleneck)
- Synthetic workloads (wrk, ab, hey) from same machine

**Local performance expectations (8-core laptop, NVMe):**
- Static file <1KB: 100,000+ req/sec (localhost)
- Static file 10KB: 50,000+ req/sec
- Concurrent connections: 50,000+ (ulimit permitting)
- Memory for 50K connections: ~100MB (2KB per connection)

**Better than cloud:** No virtualization overhead, dedicated cores, faster memory

---

## 4. RESOURCE ESTIMATION (LOCAL MACHINE)

**Developer machine requirements (already owned):**

| Component | Minimum | Recommended | Typical developer laptop |
|-----------|---------|-------------|--------------------------|
| CPU | 2 cores | 8+ cores | 8-16 cores (Apple M1/M2/M3, Intel i7/i9, AMD Ryzen 7/9) |
| RAM | 2GB | 16GB | 16-64GB |
| Storage | 1GB | 10GB | 256GB-2TB SSD/NVMe |
| OS | Linux/WSL/macOS | Linux native | Ubuntu 22.04, macOS Ventura+, Windows + WSL2 |

**All $0 (already owned).**

**Memory footprint (same as original):**
- Per-connection: 2KB × 50,000 = 100MB
- Thread pool: 16 threads × 1MB = 16MB
- Buffers: 50,000 × 4KB = 200MB (if all active, rare)
- **Total:** <500MB (fits easily)

**Storage for development:**
- Source code: <1MB
- Build artifacts: <100MB
- Test files (www root): 10-100MB (sample content)
- Logs: Negligible

---

## 5. ARCHITECTURE PATTERN (UNCHANGED)

**Choice remains:** Reactor pattern with thread pool (half-sync/half-async)

**Local advantage:** Can test with real 10,000+ concurrent connections using `wrk` from same machine (loopback handles it).

**No changes needed** — design is hardware-agnostic.

---

## 6. LOCAL DEVELOPMENT ENVIRONMENT SETUP (COMPLETE FREE STACK)

### 6.1 Operating System Options (all $0)

**Option A: Linux Native (recommended for production fidelity)**
```bash
# Ubuntu 22.04/24.04 LTS (free)
# Already installed on many dev machines, or dual-boot, or VM
```

**Option B: Windows Subsystem for Linux (WSL2) — free**
```powershell
# Windows 10/11 Pro/Home (already owned)
wsl --install -d Ubuntu-22.04
# Provides full Linux kernel, epoll, sendfile, etc.
```

**Option C: macOS (already owned)**
- Uses kqueue instead of epoll (native BSD)
- sendfile() works (different signature)
- Same design, platform-specific implementations

**Option D: Docker/Podman (containers, free)**
```bash
# Development in container, reproducible environment
docker run -it --rm -v $(pwd):/workspace ubuntu:22.04 bash
```

### 6.2 Compiler & Build Tools (all $0)

**Install on Ubuntu/Debian/WSL:**
```bash
# Complete build toolchain
sudo apt update
sudo apt install -y \
    build-essential \      # gcc, g++, make
    cmake \                # build system
    ninja-build \          # fast builder
    clang-15 \             # alternative compiler
    lld \                  # fast linker
    mold \                 # even faster linker (optional)
    libc++-dev \           # libc++ for clang
    libssl-dev \           # for HTTPS (future)
    zlib1g-dev \           # compression (future)
    gdb \                  # debugger
    valgrind \             # memory checker
    perf \                 # profiler
    linux-tools-common \   # perf events
    strace \               # syscall tracer
    ltrace \               # library call tracer
    curl \                 # testing
    netcat-openbsd \       # manual HTTP testing
    tcpdump \              # packet capture
    htop \                 # resource monitor
    iotop \                # disk I/O monitor
    nethogs                # network monitor
```

**Verify installation:**
```bash
gcc --version        # Should show 11+
clang --version      # Should show 15+
cmake --version      # Should show 3.22+
ninja --version      # Should show 1.10+
```

### 6.3 Code Editor (choose free option)

| Editor | Cost | Features | Best for |
|--------|------|----------|----------|
| **VS Code** | Free | C++ extensions, debugging, git integration | Most developers |
| **Vim/Neovim** | Free | Lightweight, keyboard-first | Terminal lovers |
| **Emacs** | Free | Extremely customizable | Power users |
| **CLion** | Free for OSS/students | Best-in-class C++ | Students/academic |
| **Qt Creator** | Free | Good C++ support | Qt developers |
| **Code::Blocks** | Free | Lightweight | Simple projects |

**VS Code setup (most common):**
```bash
# Install VS Code from microsoft.com (free)

# Install C++ extensions (all free):
# - C/C++ (Microsoft)
# - CMake Tools (Microsoft)
# - CMake (twxs)
# - C++ TestMate (for unit tests)
# - clangd (alternative language server)
```

### 6.4 Version Control (free)

```bash
# Git (already installed on most systems)
git --version

# Configure
git config --global user.name "Your Name"
git config --global user.email "your.email@example.com"

# Optional: GitHub CLI (free)
# https://cli.github.com/
```

### 6.5 Static Analysis Tools (free)

```bash
# Install additional analysis tools
sudo apt install -y \
    clang-tidy \          # Linter and static analyzer
    clang-format \        # Automatic formatting
    cppcheck \            # Another static analyzer
    flawfinder \          # Security vulnerability scanner
    iwyu \                # Include-What-You-Use
    cpplint               # Google style guide checker

# Or install via pip (for newer versions)
pip3 install cpplint cppcheck
```

**Run analysis on codebase:**
```bash
# Clang-tidy
clang-tidy src/*.cpp -- -Iinclude

# Cppcheck
cppcheck --enable=all --inconclusive --suppress=missingInclude src/

# Format all code
clang-format -i src/*.cpp include/*.h

# Include what you use
iwyu src/main.cpp
```

### 6.6 Debugging & Profiling (free)

```bash
# GDB with TUI (text user interface)
gdb --tui ./webserver

# With core dump analysis
ulimit -c unlimited
./webserver
gdb ./webserver core

# Memory leak detection
valgrind --leak-check=full --show-leak-kinds=all ./webserver

# Performance profiling
perf record --call-graph dwarf ./webserver
perf report

# Thread sanitizer (compile with -fsanitize=thread)
# Address sanitizer (compile with -fsanitize=address)
# Undefined behavior sanitizer (compile with -fsanitize=undefined)
```

---

## 7. PROJECT STRUCTURE (LOCAL FILESYSTEM)

```
~/projects/webserver/                 # Project root
├── CMakeLists.txt                    # Root CMake configuration
├── CMakePresets.json                 # CMake presets (Debug, Release, ASAN, etc.)
├── .gitignore                        # Git ignore file
├── README.md                         # Project documentation
├── LICENSE                           # Open source license (MIT recommended)
│
├── src/                              # Source code
│   ├── main.cpp                      # Entry point
│   ├── server/                       # Core server
│   │   ├── reactor.cpp/h
│   │   ├── acceptor.cpp/h
│   │   ├── connection.cpp/h
│   │   └── thread_pool.cpp/h
│   ├── http/                         # HTTP protocol
│   │   ├── parser.cpp/h
│   │   ├── request.cpp/h
│   │   ├── response.cpp/h
│   │   └── mime_types.cpp/h
│   ├── handler/                      # Request handlers
│   │   ├── file_handler.cpp/h
│   │   ├── directory_handler.cpp/h
│   │   └── error_handler.cpp/h
│   ├── log/                          # Logging
│   │   ├── logger.cpp/h
│   │   └── async_logger.cpp/h
│   └── util/                         # Utilities
│       ├── buffer.cpp/h
│       ├── ring_buffer.cpp/h
│       ├── timer.cpp/h
│       └── config.cpp/h
│
├── include/                          # Public headers (if library)
│   └── webserver/
│       └── api.h
│
├── tests/                            # Unit tests
│   ├── CMakeLists.txt
│   ├── test_parser.cpp
│   ├── test_connection.cpp
│   ├── test_ring_buffer.cpp
│   └── test_file_handler.cpp
│
├── benchmarks/                       # Performance benchmarks
│   ├── CMakeLists.txt
│   ├── benchmark_throughput.cpp
│   └── benchmark_latency.cpp
│
├── www/                              # Static files for testing
│   ├── index.html
│   ├── style.css
│   ├── script.js
│   ├── image.jpg
│   ├── large.bin (generated, 10MB)
│   └── subdir/
│       └── page.html
│
├── scripts/                          # Helper scripts
│   ├── run_tests.sh
│   ├── bench.sh
│   ├── generate_test_files.sh
│   └── valgrind_check.sh
│
├── cmake/                            # CMake modules
│   ├── compiler.cmake
│   ├── options.cmake
│   ├── dependencies.cmake
│   ├── testing.cmake
│   └── Utils.cmake
│
├── docs/                             # Documentation
│   ├── architecture.md
│   ├── api.md
│   └── deployment.md
│
└── docker/                           # Docker development
    ├── Dockerfile
    └── docker-compose.yml
```

**Create directory structure:**
```bash
mkdir -p ~/projects/webserver/{src/{server,http,handler,log,util},include/webserver,tests,benchmarks,www,scripts,cmake,docs,docker}
cd ~/projects/webserver
```

---

## 8. LOCAL DEVELOPMENT WORKFLOW (ITERATIVE)

### Phase 1: Project Scaffold (Day 1, 1 hour)

**Step 1: Initialize Git repository**
```bash
cd ~/projects/webserver
git init
echo "build/" > .gitignore
echo "*.o" >> .gitignore
echo "*.a" >> .gitignore
echo "*.so" >> .gitignore
echo "webserver" >> .gitignore
echo ".idea/" >> .gitignore
echo ".vscode/" >> .gitignore
git add .
git commit -m "Initial commit: project structure"
```

**Step 2: Create root CMakeLists.txt**
```bash
cat > CMakeLists.txt << 'EOF'
cmake_minimum_required(VERSION 3.20)
project(webserver VERSION 1.0.0 LANGUAGES CXX)

# Options
option(BUILD_TESTS "Build unit tests" ON)
option(BUILD_BENCHMARKS "Build benchmarks" OFF)
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(ENABLE_TSAN "Enable ThreadSanitizer" OFF)
option(ENABLE_COVERAGE "Enable code coverage" OFF)

# C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build type defaults
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
endif()

# Include CMake modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(cmake/compiler.cmake)
include(cmake/options.cmake)

# Main executable
add_executable(webserver src/main.cpp)
target_sources(webserver PRIVATE
    src/server/reactor.cpp
    src/server/acceptor.cpp
    src/server/connection.cpp
    src/server/thread_pool.cpp
    src/http/parser.cpp
    src/http/request.cpp
    src/http/response.cpp
    src/http/mime_types.cpp
    src/handler/file_handler.cpp
    src/handler/directory_handler.cpp
    src/handler/error_handler.cpp
    src/log/logger.cpp
    src/log/async_logger.cpp
    src/util/buffer.cpp
    src/util/ring_buffer.cpp
    src/util/timer.cpp
    src/util/config.cpp
)

target_include_directories(webserver PRIVATE include src)

# Link threads
find_package(Threads REQUIRED)
target_link_libraries(webserver PRIVATE Threads::Threads)

# Install
install(TARGETS webserver RUNTIME DESTINATION bin)
install(DIRECTORY www/ DESTINATION share/webserver/www)

# Testing
if(BUILD_TESTS)
    include(cmake/testing.cmake)
    add_subdirectory(tests)
endif()

# Benchmarks
if(BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()
EOF
```

**Step 3: Create basic main.cpp (placeholder)**
```bash
cat > src/main.cpp << 'EOF'
#include <iostream>

int main(int argc, char* argv[]) {
    std::cout << "WebServer v1.0.0" << std::endl;
    std::cout << "Starting server..." << std::endl;
    
    // TODO: Implementation
    
    return 0;
}
EOF
```

**Step 4: Create CMake compiler configuration**
```bash
cat > cmake/compiler.cmake << 'EOF'
# Compiler-specific flags
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    # Common warnings
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wshadow -Wconversion -Wsign-conversion")
    
    # Debug flags
    set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g3 -DDEBUG -fno-omit-frame-pointer")
    
    # Release flags
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG -flto=auto")
    
    # With debug info
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O2 -g -DNDEBUG")
    
    # Sanitizers
    if(ENABLE_ASAN)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address -fno-omit-frame-pointer")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=address")
    endif()
    
    if(ENABLE_UBSAN)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=undefined")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=undefined")
    endif()
    
    if(ENABLE_TSAN)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=thread")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=thread")
    endif()
    
    # Coverage
    if(ENABLE_COVERAGE)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} --coverage")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
    endif()
endif()
EOF
```

**Step 5: Create options configuration**
```bash
cat > cmake/options.cmake << 'EOF'
# Project version
set(PROJECT_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(PROJECT_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(PROJECT_VERSION_PATCH ${PROJECT_VERSION_PATCH})

# Platform detection
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(LINUX TRUE)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    set(MACOS TRUE)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(WINDOWS TRUE)
endif()

# Feature defaults
option(ENABLE_KEEPALIVE "Enable HTTP keep-alive" ON)
option(ENABLE_DIRECTORY_LISTING "Enable directory listing" OFF)
option(ENABLE_SENDFILE "Use sendfile() for file transfer" ON)
option(ENABLE_MMAP "Use mmap() for file transfer fallback" OFF)
option(ENABLE_STAT_CACHE "Enable stat() cache" ON)

# Max connections (adjustable)
set(MAX_CONNECTIONS 10000 CACHE STRING "Maximum concurrent connections")

# Configure file
configure_file(
    "${CMAKE_SOURCE_DIR}/config.h.in"
    "${CMAKE_BINARY_DIR}/config.h"
)
target_include_directories(webserver PRIVATE "${CMAKE_BINARY_DIR}")
EOF
```

**Step 6: Create config.h.in**
```bash
cat > config.h.in << 'EOF'
#pragma once

#define WEBSERVER_VERSION_MAJOR @PROJECT_VERSION_MAJOR@
#define WEBSERVER_VERSION_MINOR @PROJECT_VERSION_MINOR@
#define WEBSERVER_VERSION_PATCH @PROJECT_VERSION_PATCH@

#cmakedefine ENABLE_KEEPALIVE 1
#cmakedefine ENABLE_DIRECTORY_LISTING 1
#cmakedefine ENABLE_SENDFILE 1
#cmakedefine ENABLE_MMAP 1
#cmakedefine ENABLE_STAT_CACHE 1

#define MAX_CONNECTIONS @MAX_CONNECTIONS@

#cmakedefine LINUX 1
#cmakedefine MACOS 1
#cmakedefine WINDOWS 1
EOF
```

**Step 7: Create sample test file (placeholder)**
```bash
mkdir -p tests
cat > tests/CMakeLists.txt << 'EOF'
add_executable(webserver_tests
    test_parser.cpp
    test_ring_buffer.cpp
)

target_link_libraries(webserver_tests PRIVATE webserver)
add_test(NAME webserver_tests COMMAND webserver_tests)
EOF
```

**Step 8: Build and test scaffold**
```bash
# Configure
cmake -B build -DCMAKE_BUILD_TYPE=Debug -G Ninja

# Build
cmake --build build

# Run placeholder
./build/webserver

# Should output:
# WebServer v1.0.0
# Starting server...
```

**Success criteria:** Project builds, runs, exits cleanly.

---

### Phase 2: Core Infrastructure (Days 2-5)

**Implement in this order:**

1. **Ring buffer (lock-free SPSC)** — `src/util/ring_buffer.cpp/h`
   - Fixed-size power-of-two buffer
   - Atomic head/tail with memory barriers
   - Push/pop operations (non-blocking)

2. **Thread pool** — `src/server/thread_pool.cpp/h`
   - Fixed number of worker threads
   - Work queue (using ring buffer)
   - Graceful shutdown

3. **Timer manager** — `src/util/timer.cpp/h`
   - Timing wheel or priority queue
   - Timeout detection (idle connections)

4. **Configuration parser** — `src/util/config.cpp/h`
   - Command line arguments (getopt)
   - Config file (JSON or YAML, start with CLI only)

**Each sub-phase:**
- Write header file (interface)
- Write implementation
- Write unit test (tests/test_*.cpp)
- Compile and test
- Commit to git

**Build commands for each iteration:**
```bash
# Configure once (add new files to CMakeLists.txt as you go)
cmake -B build -DCMAKE_BUILD_TYPE=Debug

# Build after changes
cmake --build build -j $(nproc)

# Run specific test
./build/tests/webserver_tests --gtest_filter=RingBufferTest.*

# Quick check
ctest --test-dir build --output-on-failure
```

---

### Phase 3: HTTP Protocol (Days 6-8)

**Implementation order:**

1. **Request parser** — `src/http/parser.cpp/h`
   - Incremental state machine (states: method, uri, version, headers, body)
   - Parse GET request line
   - Parse headers into key-value pairs
   - Handle chunked encoding (optional first)

2. **Response generator** — `src/http/response.cpp/h`
   - Status codes (200, 304, 400, 403, 404, 500)
   - Header formatting
   - Buffer management

3. **MIME types** — `src/http/mime_types.cpp/h`
   - Extension to content-type mapping
   - Static hash table or `std::unordered_map`

**Test each with unit tests:**
```cpp
// Example test pattern
TEST(ParserTest, ParseSimpleGet) {
    Parser parser;
    const char* data = "GET /index.html HTTP/1.1\r\nHost: localhost\r\n\r\n";
    auto result = parser.parse(data, strlen(data));
    ASSERT_EQ(result, ParseResult::Complete);
    ASSERT_EQ(parser.get_method(), "GET");
    ASSERT_EQ(parser.get_uri(), "/index.html");
}
```

**Manual test with netcat:**
```bash
# Terminal 1: Run server
./build/webserver --port 8080 --root ./www

# Terminal 2: Send manual HTTP request
echo -e "GET /index.html HTTP/1.1\r\nHost: localhost\r\n\r\n" | nc localhost 8080
```

---

### Phase 4: Event Reactor (Days 9-12)

**Implementation order:**

1. **Epoll wrapper (Linux)** — `src/server/reactor.cpp`
   - `epoll_create1()`
   - `epoll_ctl()` (ADD, MOD, DEL)
   - `epoll_wait()` loop
   - Edge-triggered (EPOLLET)

2. **Kqueue wrapper (macOS/BSD)** — conditional compile
   - Same interface as epoll
   - `kqueue()`, `kevent()`

3. **Acceptor** — `src/server/acceptor.cpp`
   - Create socket, bind, listen
   - Set non-blocking
   - Register with reactor

4. **Connection** — `src/server/connection.cpp`
   - State machine (READING, PROCESSING, WRITING, CLOSED)
   - Read buffer management
   - Write buffer queue

5. **Integration** — Connect all components
   - Reactor accepts connections
   - Reads data, invokes parser
   - Enqueues to thread pool

**Test with load generator (from separate terminal):**
```bash
# Install wrk
sudo apt install wrk

# Run server in one terminal
./build/webserver --port 8080 --root ./www

# Load test from another
wrk -t4 -c100 -d10s http://localhost:8080/index.html
```

**Expected output:**
```
Running 10s test @ http://localhost:8080/index.html
  4 threads and 100 connections
  Thread Stats   Avg      Stdev     Max   +/- Stdev
    Latency     1.23ms    0.45ms   12.3ms   85.00%
    Req/Sec    25.34k     2.12k    32.10k    75.00%
  1,015,234 requests in 10.01s, 45.12MB read
Requests/sec: 101,423.45
Transfer/sec:      4.51MB
```

**Success criteria:** >50,000 req/sec on localhost (modern laptop)

---

### Phase 5: File Serving (Days 13-15)

**Implementation order:**

1. **File handler** — `src/handler/file_handler.cpp`
   - Path sanitization (prevent directory traversal)
   - `stat()` to get file metadata
   - Open file descriptor
   - Set Last-Modified header
   - Check If-Modified-Since (304)

2. **sendfile() integration** — zero-copy
   - Linux: `sendfile()`
   - macOS: `sendfile()` (different signature)
   - Fallback: read/write pair (portable)

3. **Directory handler** (optional) — `src/handler/directory_handler.cpp`
   - Generate HTML listing
   - Sort entries alphabetically
   - Link to parent directory

4. **Error handler** — `src/handler/error_handler.cpp`
   - HTML error pages
   - Configurable error documents

**Test with various file types:**
```bash
# Create test files
echo "Hello World" > www/small.txt
dd if=/dev/zero of=www/1MB.bin bs=1024 count=1024
dd if=/dev/zero of=www/10MB.bin bs=1024 count=10240

# Test each
wrk -t2 -c10 -d5s http://localhost:8080/small.txt
wrk -t2 -c10 -d5s http://localhost:8080/1MB.bin
wrk -t2 -c10 -d5s http://localhost:8080/10MB.bin
```

---

### Phase 6: Logging & Observability (Days 16-17)

**Implementation order:**

1. **Async logger** — `src/log/async_logger.cpp`
   - Ring buffer for log messages
   - Dedicated logger thread
   - Batch writes to disk
   - Configurable log levels

2. **Access log** — Combined Log Format
   ```
   127.0.0.1 - - [03/May/2026:12:34:56 +0000] "GET /index.html HTTP/1.1" 200 1234
   ```

3. **Metrics endpoint** — `/metrics` (Prometheus format)
   ```text
   # HELP http_requests_total Total HTTP requests
   # TYPE http_requests_total counter
   http_requests_total{method="GET",status="200"} 12345
   
   # HELP http_request_duration_ms HTTP request latency (milliseconds)
   # TYPE http_request_duration_ms histogram
   http_request_duration_ms_bucket{le="1"} 10000
   http_request_duration_ms_bucket{le="5"} 15000
   ```

**Test logging:**
```bash
# Run server
./build/webserver --log-file /tmp/webserver.log

# Generate requests
wrk -t2 -c10 -d10s http://localhost:8080/

# Check log
tail -f /tmp/webserver.log
```

---

### Phase 7: Keep-Alive & Timeouts (Days 18-19)

**Implementation order:**

1. **Connection keep-alive**
   - Parse `Connection: keep-alive` header
   - Don't close socket after response
   - Reset state for next request
   - Limit requests per connection (e.g., 100)

2. **Timeout manager**
   - Track last activity per connection
   - Periodic scan (every 100ms)
   - Close idle connections (default 30 seconds)
   - Timeout read operations (5 seconds)

**Test keep-alive:**
```bash
# Use wrk (automatically uses keep-alive)
wrk -t2 -c10 -d10s --latency http://localhost:8080/

# Compare with connection-per-request
wrk -t2 -c10 -d10s --no-keepalive http://localhost:8080/
# Expect significantly lower throughput without keepalive
```

---

### Phase 8: Performance Optimization (Days 20-22)

**Optimization order (ordered by impact):**

1. **stat() cache**
   - Cache `struct stat` with TTL (1-5 seconds)
   - Use `std::unordered_map` with timestamp
   - Invalidate on change (inotify optional)

2. **Edge-triggered epoll** (already selected)
   - Ensure EAGAIN handling is correct
   - Test with high connection count

3. **Thread affinity** (CPU pinning)
   - Pin reactor thread to core 0
   - Pin workers to cores 1..N
   - Use `pthread_setaffinity_np`

4. **Memory pool** (reuse buffers)
   - Preallocate connection array
   - Reuse buffers across keep-alive

**Measure before/after each optimization:**
```bash
# Baseline
./build/webserver &
wrk -t4 -c1000 -d30s http://localhost:8080/10KB.bin > baseline.txt

# After optimization
./build/webserver-opt &
wrk -t4 -c1000 -d30s http://localhost:8080/10KB.bin > optimized.txt

# Compare
diff baseline.txt optimized.txt
```

---

### Phase 9: Security Hardening (Days 23-24)

**Implement (all free, all local):**

1. **Path traversal prevention**
   - `realpath()` on resolved path
   - Check prefix matches document root
   - Reject `..` sequences

2. **Resource limits**
   - `setrlimit(RLIMIT_NOFILE, ...)`
   - `setrlimit(RLIMIT_NPROC, ...)`
   - `prctl(PR_SET_DUMPABLE, 0)` for core dumps

3. **Seccomp-BPF (Linux)**
   - Restrict syscalls to only needed set
   - `socket`, `bind`, `listen`, `accept`, `epoll_*`, `read`, `write`, `sendfile`, `stat`, `open`, `close`

4. **Drop privileges**
   - Start as root (if binding to port 80)
   - `setuid()` to nobody/www-data after bind

**Test security:**
```bash
# Attempt directory traversal
curl http://localhost:8080/../../etc/passwd
# Should return 403 Forbidden, not file contents

# Resource exhaustion
wrk -t1 -c10000 -d5s http://localhost:8080/
# Should handle gracefully, not crash
```

---

### Phase 10: Testing & Validation (Days 25-26)

**Comprehensive test suite:**

```bash
# Unit tests (all modules)
ctest --test-dir build --output-on-failure

# Memory leak test
valgrind --leak-check=full ./build/webserver --port 8080 &
wrk -t2 -c100 -d10s http://localhost:8080/
killall webserver

# Thread sanitizer (compile with -fsanitize=thread)
cmake -B build-tsan -DENABLE_TSAN=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-tsan
./build-tsan/webserver &
wrk -t4 -c1000 -d30s http://localhost:8080/

# Address sanitizer
cmake -B build-asan -DENABLE_ASAN=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-asan
./build-asan/webserver &
wrk -t4 -c1000 -d30s http://localhost:8080/

# Load test at limit
wrk -t8 -c20000 -d60s http://localhost:8080/1KB.bin

# Chaos testing
# Kill server mid-request, check recovery
# Fill disk, check graceful degradation
# Simulate file descriptor exhaustion
```

**Acceptance criteria (all must pass):**
- [ ] Unit test pass rate 100%
- [ ] Valgrind: 0 bytes definitely lost
- [ ] ASAN: 0 memory errors
- [ ] TSAN: 0 data races
- [ ] Throughput: >50,000 req/sec (1KB file, localhost)
- [ ] Latency p99: <5ms (1KB file, 1000 concurrent)
- [ ] C10K: 10,000 concurrent connections established
- [ ] Path traversal: returns 403
- [ ] Keep-alive works (reuse connections)
- [ ] Graceful shutdown (no fd leaks)
- [ ] 24-hour soak test: no memory growth

---

## 9. COMPLETE LOCAL DEVELOPMENT CHECKLIST

**Development Environment (Day 1):**
- [ ] Linux/WSL2/macOS ready
- [ ] GCC/Clang installed (`gcc --version`)
- [ ] CMake installed (`cmake --version`)
- [ ] Ninja installed (`ninja --version`)
- [ ] Git initialized (`git init`)
- [ ] VS Code/Vim/Emacs configured
- [ ] Debugger ready (GDB/LLDB)
- [ ] Profiling tools (`perf`, `valgrind`)

**Build System (Day 1-2):**
- [ ] CMakeLists.txt written
- [ ] Compiler flags configured
- [ ] Out-of-source builds working
- [ ] Debug/Release builds configured
- [ ] Unit test framework integrated

**Core Components (Days 2-5):**
- [ ] Lock-free ring buffer
- [ ] Thread pool
- [ ] Timer manager
- [ ] Configuration parser

**HTTP Protocol (Days 6-8):**
- [ ] Request parser (GET, HEAD)
- [ ] Response generator
- [ ] MIME types mapping
- [ ] Header parsing

**Event Reactor (Days 9-12):**
- [ ] Epoll/kqueue wrapper
- [ ] Acceptor with non-blocking sockets
- [ ] Connection state machine
- [ ] Reactor loop integration

**File Serving (Days 13-15):**
- [ ] Path sanitization (security)
- [ ] sendfile() zero-copy
- [ ] Directory listing (optional)
- [ ] Error pages (404, 403, 500)

**Observability (Days 16-17):**
- [ ] Async logger
- [ ] Access log (combined format)
- [ ] Metrics endpoint (/metrics)
- [ ] Performance histograms

**Keep-Alive & Timeouts (Days 18-19):**
- [ ] Connection keep-alive
- [ ] Request timeout (5s)
- [ ] Idle timeout (30s)
- [ ] Max requests per connection

**Optimization (Days 20-22):**
- [ ] stat() cache
- [ ] Thread affinity
- [ ] Buffer pooling
- [ ] Profile-guided optimization

**Security (Days 23-24):**
- [ ] Path traversal protection
- [ ] Resource limits (ulimit)
- [ ] Privilege dropping
- [ ] Seccomp filter (optional)

**Validation (Days 25-26):**
- [ ] All unit tests pass
- [ ] Valgrind clean
- [ ] ASAN clean
- [ ] TSAN clean
- [ ] Load test >50K req/sec
- [ ] C10K test passes
- [ ] 24-hour soak test

**Documentation (Ongoing):**
- [ ] README with build instructions
- [ ] API documentation
- [ ] Architecture diagram
- [ ] Deployment guide (for cloud later)

---

## 10. LOCAL VS CLOUD: WHAT STAYS, WHAT CHANGES

| Aspect | Local Development | Cloud Deployment (Future) |
|--------|-------------------|--------------------------|
| **Code** | Same codebase | Same codebase |
| **Build** | Same CMake | Same CMake |
| **Tests** | Same test suite | Same test suite |
| **Config** | Port 8080, localhost | Port 80, domain name |
| **Logging** | Write to /tmp | Write to /var/log, rotation |
| **SSL** | None (HTTP only) | Let's Encrypt + Nginx |
| **Daemon** | Foreground (debug) | systemd service |
| **Monitoring** | Manual (htop, curl) | UptimeRobot + Telegram |
| **Deployment** | `./build/webserver` | `systemctl start webserver` |

**Zero changes required to core code** — only configuration and surrounding infrastructure.

---

## 11. IMMEDIATE NEXT STEPS (TODAY)

**First hour (set up environment):**
```bash
# 1. Create project directory
mkdir -p ~/projects/webserver
cd ~/projects/webserver

# 2. Initialize git
git init

# 3. Create directory structure (copy script from above)

# 4. Create placeholder CMakeLists.txt

# 5. Create placeholder src/main.cpp

# 6. Build and run
cmake -B build -G Ninja
cmake --build build
./build/webserver
```

**First day (complete Phase 1):**
- All scaffold in place
- CMake builds without errors
- Git commits for each step

**First week (Phases 2-3):**
- Ring buffer working
- Thread pool working
- HTTP parser working
- Unit tests passing

**First month (Phases 4-8):**
- Reactor + epoll working
- Static file serving working
- Keep-alive working
- Performance >50K req/sec

**End of month 1:** Production-quality web server running locally, ready for cloud deployment.

---

## 12. TROUBLESHOOTING LOCAL DEVELOPMENT

| Problem | Likely Cause | Solution |
|---------|--------------|----------|
| `address already in use` | Another process on port 8080 | `sudo lsof -i :8080`, kill process |
| `Too many open files` | FD limit too low | `ulimit -n 65535` |
| `sendfile() not found` | macOS different signature | Use `#ifdef __APPLE__` conditional |
| `epoll not found` | Not on Linux | Use kqueue for macOS, poll/select fallback |
| `Connection refused` | Server not running | Check `ps aux \| grep webserver` |
| `Segmentation fault` | Memory bug | Run with `valgrind` or `gdb` |
| `ThreadSanitizer: data race` | Concurrency bug | Fix locking or use lock-free properly |
| `Slow performance (<10K req/sec)` | Not using sendfile() | Verify `ENABLE_SENDFILE=ON` |
| `Memory leak` | Not freeing connections | `valgrind --leak-check=full` |

---

## 13. SUCCESS METRICS (LOCAL ONLY)

**Minimum viable product (MVP):**
- [ ] Single-threaded, blocking server works
- [ ] Serves GET requests for static files
- [ ] Returns 404 for missing files
- [ ] Runs on developer machine

**Production-ready (end of month 1):**
- [ ] All 25 sections of original design implemented
- [ ] 10,000 concurrent connections handled
- [ ] 50,000+ req/sec throughput (1KB file)
- [ ] p99 latency <5ms
- [ ] Zero memory leaks (valgrind)
- [ ] Zero data races (TSAN)
- [ ] Unit test coverage >80%

**Ready for deployment (end of month 1):**
- [ ] Code complete
- [ ] Tests passing in CI (GitHub Actions free)
- [ ] Documentation written
- [ ] Can deploy to Oracle Free Tier without changes

---

## 14. COST SUMMARY (MONTH 1)

| Item | Cost | Notes |
|------|------|-------|
| Developer laptop | $0 | Already owned |
| OS (Linux/WSL/macOS) | $0 | Free |
| Compiler (GCC/Clang) | $0 | Open source |
| CMake/Ninja | $0 | Open source |
| Editor (VS Code/Vim) | $0 | Free tier |
| Git/GitHub | $0 | Free private repos |
| CI/CD (GitHub Actions) | $0 | 2,000 minutes/month |
| Debugging tools (gdb/valgrind) | $0 | Included in OS |
| Profiling (perf) | $0 | Linux kernel built-in |
| Load testing (wrk) | $0 | Open source |
| **TOTAL** | **$0.00** | **No cloud, no deployment** |

---

**This is a complete local development plan — all tools free, all resources already owned. No cloud, no credit card, no deployment until you're ready. Build first, deploy later (still for $0).**