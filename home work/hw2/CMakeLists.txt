cmake_minimum_required(VERSION 3.16)
project(rps_game LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(rps_server server.cpp)
add_executable(rps_client client.cpp)

target_compile_options(rps_server PRIVATE -Wall -Wextra -Wpedantic)
target_compile_options(rps_client PRIVATE -Wall -Wextra -Wpedantic)
