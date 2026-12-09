cmake_minimum_required(VERSION 3.16)
project(support_tickets LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_executable(tickets_server server.cpp)
add_executable(tickets_client client.cpp)

target_link_libraries(tickets_server PRIVATE Threads::Threads)

if(WIN32)
    target_link_libraries(tickets_server PRIVATE ws2_32)
    target_link_libraries(tickets_client PRIVATE ws2_32)
endif()
