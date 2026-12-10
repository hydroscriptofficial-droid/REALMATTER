#include "../engine/particles/ParticlePool.hpp"

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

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

void testFill4096Particles() {
    constexpr std::size_t CAPACITY = 4096;

    realmatter::ParticlePool pool(CAPACITY);
    std::vector<realmatter::ParticleHandle> handles;
    handles.reserve(CAPACITY);

    for (std::size_t i = 0; i < CAPACITY; ++i) {
        auto handle = pool.create(
            static_cast<float>(i),
            static_cast<float>(i * 2),
            0.0f,
            0.0f,
            1.0f,
            1
        );

        if (!handle) {
            check(false, "Fill all 4096 particle slots");
            return;
        }

        handles.push_back(*handle);
    }

    const auto stats = pool.stats();

    check(
        stats.capacity == CAPACITY &&
        stats.active == CAPACITY &&
        stats.available == 0,
        "All 4096 slots are active"
    );

    check(
        stats.bytes_per_particle_slot == 37 &&
        stats.estimated_payload_bytes == 4096u * 37u,
        "Memory estimate for 4096 particle slots"
    );

    const auto extra = pool.create(0, 0, 0, 0, 1, 1);

    check(
        !extra,
        "Pool refuses particle 4097"
    );

    realmatter::ParticleSnapshot snapshot;

    check(
        pool.read(handles.front(), snapshot) &&
        snapshot.x == 0.0f &&
        pool.read(handles.back(), snapshot) &&
        snapshot.x == 4095.0f,
        "First and last particles remain readable"
    );

    bool destroyed_all = true;

    for (const auto handle : handles) {
        if (!pool.destroy(handle)) {
            destroyed_all = false;
        }
    }

    const auto empty_stats = pool.stats();

    check(
        destroyed_all &&
        empty_stats.active == 0 &&
        empty_stats.available == CAPACITY,
        "All 4096 particles can be destroyed"
    );

    check(
        !pool.destroy(handles.front()),
        "Double destruction is rejected"
    );
}

void testRepeatedReuse() {
    realmatter::ParticlePool pool(64);

    bool success = true;

    for (int cycle = 0; cycle < 100; ++cycle) {
        std::vector<realmatter::ParticleHandle> handles;
        handles.reserve(64);

        for (int i = 0; i < 64; ++i) {
            auto handle = pool.create(
                static_cast<float>(i),
                static_cast<float>(cycle),
                0.0f,
                0.0f,
                1.0f,
                2
            );

            if (!handle) {
                success = false;
                break;
            }

            handles.push_back(*handle);
        }

        for (const auto handle : handles) {
            if (!pool.destroy(handle)) {
                success = false;
            }
        }

        if (!success) {
            break;
        }
    }

    check(
        success &&
        pool.stats().active == 0 &&
        pool.stats().available == 64,
        "100 create/destroy reuse cycles"
    );
}

}

int main() {
    std::cout << "REALMATTER PARTICLE POOL STRESS TESTS\n";

    testFill4096Particles();
    testRepeatedReuse();

    std::cout << "\nFailures: " << failures << '\n';

    return failures == 0 ? 0 : 1;
}
