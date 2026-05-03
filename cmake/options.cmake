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
target_include_directories(webserver_lib PUBLIC "${CMAKE_BINARY_DIR}")
