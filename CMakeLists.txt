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

# Library with all sources
add_library(webserver_lib STATIC
    src/server/reactor.cpp
    src/server/acceptor.cpp
    src/server/connection.cpp
    src/server/thread_pool.cpp
    src/server/metrics.cpp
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
    src/util/stat_cache.cpp
)
target_include_directories(webserver_lib PUBLIC include src)

# Main executable
add_executable(webserver src/main.cpp)
target_link_libraries(webserver PRIVATE webserver_lib)

# Link threads
find_package(Threads REQUIRED)
target_link_libraries(webserver_lib PUBLIC Threads::Threads)

# Now include options which modifies webserver_lib
include(cmake/options.cmake)

# Install
install(TARGETS webserver RUNTIME DESTINATION bin)
install(DIRECTORY www/ DESTINATION share/webserver/www)

# Testing
if(BUILD_TESTS)
    add_subdirectory(tests)
endif()

# Benchmarks
if(BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()
