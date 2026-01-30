cmake_minimum_required(VERSION 3.30 FATAL_ERROR)

set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "d0edc3af-4c50-42ea-a356-e2862fe7a444")
set(CMAKE_CXX_MODULE_STD 1)

project(lsm_tree LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(lsm_tree
    src/main.cpp
)

target_sources(lsm_tree PUBLIC
    FILE_SET CXX_MODULES
    BASE_DIRS src
    FILES src/skip-list.cppm
)
