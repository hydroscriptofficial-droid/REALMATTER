cmake_minimum_required(VERSION 3.22)

project(REALMATTER
    VERSION 0.3.3
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(realmatter_core STATIC
    engine/core/Engine.cpp
    engine/core/FixedTimestep.cpp
    engine/world/Chunk.cpp
    engine/world/World.cpp
    engine/particles/ParticlePool.cpp
)

target_include_directories(realmatter_core
    PUBLIC
        engine/core
        engine/world
        engine/particles
)

target_compile_options(realmatter_core PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

add_executable(realmatter
    engine/core/main.cpp
)

target_link_libraries(realmatter PRIVATE realmatter_core)

include(CTest)

if(BUILD_TESTING)
    add_executable(realmatter_tests
        tests/test_engine.cpp
    )

    target_link_libraries(realmatter_tests
        PRIVATE realmatter_core
    )

    add_test(
        NAME REALMATTER_Core_Tests
        COMMAND realmatter_tests
    )

    add_executable(realmatter_particle_tests
        tests/test_particle_pool.cpp
    )

    target_link_libraries(realmatter_particle_tests
        PRIVATE realmatter_core
    )

    add_test(
        NAME REALMATTER_ParticlePool_Tests
        COMMAND realmatter_particle_tests
    )

    add_executable(realmatter_particle_stress_tests
        tests/test_particle_pool_stress.cpp
    )

    target_link_libraries(realmatter_particle_stress_tests
        PRIVATE realmatter_core
    )

    add_test(
        NAME REALMATTER_ParticlePool_Stress_Tests
        COMMAND realmatter_particle_stress_tests
    )
endif()
