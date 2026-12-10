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

## Particle Pool v0.3 initial stage

Implemented:

- Structure-of-Arrays particle storage
- Fixed-capacity allocation
- Create and destroy operations
- Generation-checked particle handles
- Particle snapshots
- Validated position, velocity, and mass updates
- Capacity and active-count statistics
- Dedicated Particle Pool unit tests

Initial test capacity: 4,096 particles is the planned engine default,
while the current tests use smaller capacities to verify boundaries.

The Particle Pool is currently an independent engine subsystem.
It is not yet connected to the World or a physics solver.

## Particle Pool v0.3.1 validation

Additional validation:

- Fill all 4,096 configured test slots.
- Reject allocation beyond capacity.
- Read the first and last particle.
- Destroy all active particles.
- Reject double destruction.
- Repeat create/destroy cycles 100 times.
- Confirm the pool returns to its original empty state.

The stress test validates lifecycle and capacity behavior.
It does not claim a target FPS or benchmark performance.


## Particle Pool v0.3.2 memory accounting

The Particle Pool reports:
- Bytes per particle slot.
- Estimated payload bytes for the configured capacity.
- Saturation at the maximum `size_t` value if multiplication would overflow.

The estimate covers array payload only. It excludes allocator metadata,
vector objects, and memory used by other engine systems.

## Particle Pool v0.3.3 memory budget guard

Implemented:
- Optional byte budget for ParticlePool construction.
- Rejects a capacity when its estimated payload exceeds the budget.
- Rejects payload-size arithmetic overflow before allocation.
- Preserves the original constructor for existing callers.
- Tests below-budget, exact-budget, and overflow cases.

The budget applies to estimated array payload, not exact process RAM.
Allocator metadata, vector objects, allocator over-allocation, and other
engine systems are outside this estimate.
