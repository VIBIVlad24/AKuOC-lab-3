cmake_minimum_required(VERSION 3.10)
project(akos-lab2 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(net_common src/common/net_common.cpp)
target_include_directories(net_common PUBLIC include)

add_executable(server src/server/main.cpp)
target_link_libraries(server PRIVATE net_common)

add_executable(client src/client/main.cpp)
target_link_libraries(client PRIVATE net_common)