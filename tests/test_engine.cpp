#include "../engine/core/Engine.hpp"
#include "../engine/core/FixedTimestep.hpp"

#include <cmath>
#include <iostream>
#include <limits>

namespace {

int failures = 0;

void check(bool condition, const char* name) {
    if (condition) {
        std::cout << "[PASS] " << name << '\n';
    } else {
        std::cout << "[FAIL] " << name << '\n';
        ++failures;
    }
}

void testWorldHasEightChunks() {
    check(
        realmatter::World::chunkCount() == 8,
        "World contains exactly 8 chunks"
    );
}

void testAllChunksSimulate() {
    realmatter::Engine engine;
    engine.initialize();

    const auto result = engine.advanceFrame(1.0 / 30.0);

    bool valid = result.steps == 2;

    for (std::size_t i = 0; i < 8; ++i) {
        valid = valid &&
            engine.world().chunk(i).simulationTicks() == 2;
    }

    check(valid, "All 8 chunks simulate every world step");
}

void testFixedTimestep() {
    realmatter::FixedTimestep timer;

    std::uint32_t steps = 0;

    for (int i = 0; i < 60; ++i) {
        timer.advance(
            1.0 / 60.0,
            [&steps](double) {
                ++steps;
            }
        );
    }

    check(steps == 60, "Fixed timestep runs 60 steps");
}

void testBacklogIsRetained() {
    realmatter::FixedTimestepConfig config;
    config.fixed_delta_seconds = 0.01;
    config.max_frame_delta_seconds = 0.25;
    config.max_steps_per_frame = 2;

    realmatter::FixedTimestep timer(config);

    const auto result = timer.advance(
        0.10,
        [](double) {}
    );

    check(
        result.steps == 2 &&
        result.overloaded &&
        std::abs(result.accumulated_seconds - 0.08) < 1e-9,
        "Excess simulation backlog is retained"
    );
}

void testLargeFrameDeltaIsReported() {
    realmatter::FixedTimestep timer;

    const auto result = timer.advance(
        1.0,
        [](double) {}
    );

    check(
        std::abs(result.discarded_seconds - 0.75) < 1e-9,
        "Large frame-time discard is reported"
    );
}

void testInvalidDelta() {
    realmatter::FixedTimestep timer;

    const auto result = timer.advance(
        std::numeric_limits<double>::quiet_NaN(),
        [](double) {}
    );

    check(
        result.steps == 0,
        "Invalid frame delta does not advance simulation"
    );
}

void testEngineLifecycle() {
    realmatter::Engine engine;

    const bool first = engine.initialize();
    const bool second = engine.initialize();

    engine.shutdown();

    check(
        first && second && !engine.isInitialized(),
        "Engine initialization and shutdown"
    );
}

}

int main() {
    std::cout << "REALMATTER v0.2 TEST SUITE\n";

    testWorldHasEightChunks();
    testAllChunksSimulate();
    testFixedTimestep();
    testBacklogIsRetained();
    testLargeFrameDeltaIsReported();
    testInvalidDelta();
    testEngineLifecycle();

    std::cout << "\nFailures: " << failures << '\n';

    return failures == 0 ? 0 : 1;
}
