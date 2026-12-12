cmake_minimum_required(VERSION 3.16)
project(REALMATTER VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(RM_BUILD_TESTS "Build REALMATTER unit tests" ON)
option(RM_BUILD_JNI "Build Android JNI shared library" OFF)

add_library(rm_engine STATIC
    engine/core/Version.cpp
    engine/core/MemoryBudget.cpp
    engine/materials/MaterialTable.cpp
    engine/materials/ElementLoader.cpp
    engine/materials/ElementTexture.cpp
    engine/materials/ReactionSystem.cpp
    engine/materials/elements/water.cpp
    engine/materials/elements/uranium.cpp
    engine/materials/elements/plutonium.cpp
    engine/materials/elements/proton.cpp
    engine/materials/elements/neutron.cpp
    engine/materials/elements/radioactive_elements.cpp
    engine/materials/elements/common_elements.cpp
    engine/materials/elements/chemical_elements.cpp
    engine/particles/ParticlePool.cpp
    engine/simulation/StepRunner.cpp
    engine/grid/SpatialGrid.cpp
    engine/simulation/SimulationWorld.cpp
    engine/gui/GuiSystem.cpp
)

target_include_directories(rm_engine
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/engine
)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(rm_engine PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

if(RM_BUILD_JNI)
    add_library(realmatter_jni SHARED
        engine/jni/RealmatterJni.cpp
    )
    target_link_libraries(realmatter_jni PRIVATE rm_engine)
    if(ANDROID)
        target_link_libraries(realmatter_jni PRIVATE android)
    endif()
endif()

if(RM_BUILD_TESTS)
    enable_testing()
    add_executable(rm_tests
        tests/test_main.cpp
        tests/test_memory_budget.cpp
        tests/test_particle_pool.cpp
        tests/test_spatial_grid.cpp
        tests/test_material_table.cpp
        tests/test_element_loader.cpp
        tests/test_modular_elements.cpp
        tests/test_simulation_world.cpp
        tests/test_gui_system.cpp
        tests/test_v1_5_0_features.cpp
        tests/test_v1_7_0_features.cpp
        tests/test_v2_0_0_features.cpp
    )
    target_link_libraries(rm_tests PRIVATE rm_engine)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(rm_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    endif()
    add_test(NAME realmatter_v2_0_0_tests COMMAND rm_tests)
endif()
