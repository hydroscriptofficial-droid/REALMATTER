cmake_minimum_required(VERSION 3.22)

project(REALMATTER
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(realmatter_core STATIC
    engine/core/Engine.cpp
)

target_include_directories(realmatter_core
    PUBLIC engine/core
)

add_executable(realmatter
    engine/core/main.cpp
)

target_link_libraries(realmatter PRIVATE realmatter_core)
