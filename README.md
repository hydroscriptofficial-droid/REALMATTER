# REALMATTER

**REAL Physics. Real Matter. Real Simulation.**

Android-first 2D physics sandbox.

## Platform

- Android 12+
- C++17
- CMake
- OpenGL ES 3.0+ (planned rendering backend)
- 8 simulation chunks
- 2 GB hard process memory budget

## Engine v0.2

Implemented:

- Fixed timestep simulation clock
- 60 Hz default simulation rate
- Frame-time input validation
- Explicit reporting of discarded frame time
- Retained simulation backlog when step budget is reached
- World Manager
- Exactly 8 chunks
- All chunks receive every simulation step
- Automated core tests

Not yet implemented:

- Particle physics
- Pressure solver
- Thermal solver
- Material interactions
- Rendering
- Android application lifecycle

## Build

    cmake -S . -B build -G Ninja -DBUILD_TESTING=ON
    cmake --build build
    ctest --test-dir build --output-on-failure

## Run

    ./build/realmatter

## Design note

This version is a simulation foundation, not yet a complete
physics simulator or Android APK.
