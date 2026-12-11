cmake_minimum_required(VERSION 3.10)
project(akos-lab2 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_executable(parallel_app 
    src/main.cpp 
    src/image_processor.cpp
)

target_include_directories(parallel_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(parallel_app PRIVATE Threads::Threads)