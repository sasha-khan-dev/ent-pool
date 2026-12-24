cmake_minimum_required(VERSION 3.15)
project (EntPool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(EntPool
    src/main.cpp
    src/entpool.cpp
)

target_include_directories(EntPool PRIVATE include)