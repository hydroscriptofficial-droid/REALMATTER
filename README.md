# REALMATTER

**REAL Physics. Real Matter. Real Simulation.**

REALMATTER is an Android-first 2D physics sandbox.

## Project

- Platform: Android 12+
- Language: C++17
- Build system: CMake
- Rendering target: OpenGL ES 3.0+
- World: 2D sandbox with 8 simulation chunks
- Memory budget: 2 GB hard process limit

## Architecture

The engine is divided into independent systems:

- Core
- Physics
- Pressure
- Thermal
- Particles
- Elements
- Chunks
- Memory
- Rendering
- Visualization

## Development

The initial C++ core is a development skeleton.
It is not yet a complete Android application or physics simulator.

Build with CMake:

    cmake -S . -B build -G Ninja
    cmake --build build

Run the native Termux smoke test:

    ./build/realmatter
