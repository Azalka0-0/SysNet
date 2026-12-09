cmake_minimum_required(VERSION 3.16)
project(oop_socket LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(oop_server server.cpp)
add_executable(oop_client client.cpp)

if(APPLE)
    target_compile_options(oop_server PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(oop_client PRIVATE -Wall -Wextra -Wpedantic)
elseif(UNIX)
    target_compile_options(oop_server PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(oop_client PRIVATE -Wall -Wextra -Wpedantic)
endif()
