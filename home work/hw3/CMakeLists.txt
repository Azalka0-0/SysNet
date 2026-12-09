cmake_minimum_required(VERSION 3.16)
project(http_server LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(http_server
    src/server.cpp
    src/response.cpp
)

target_include_directories(http_server PRIVATE include)

if(APPLE)
    target_link_libraries(http_server PRIVATE)
endif()
