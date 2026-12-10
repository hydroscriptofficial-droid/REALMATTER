#include "../engine/particles/ParticlePool.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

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

void testInitialCapacity() {
    realmatter::ParticlePool pool(4);
    const auto stats = pool.stats();

    check(
        stats.capacity == 4 &&
        stats.active == 0 &&
        stats.available == 4,
        "Initial pool capacity and counters"
    );
}

void testMemoryAccounting() {
    realmatter::ParticlePool pool(4);
    const auto stats = pool.stats();

    check(
        stats.bytes_per_particle_slot == 37 &&
        stats.estimated_payload_bytes == 148,
        "Memory accounting for four particle slots"
    );
}

void testMemoryBudgetGuard() {
    bool rejected_below_budget = false;
    bool accepted_exact_budget = false;

    try {
        realmatter::ParticlePool pool(4, 147);
    } catch (const std::length_error&) {
        rejected_below_budget = true;
    }

    try {
        realmatter::ParticlePool pool(4, 148);
        accepted_exact_budget = pool.stats().capacity == 4;
    } catch (...) {
        accepted_exact_budget = false;
    }

    check(
        rejected_below_budget && accepted_exact_budget,
        "Memory budget rejects insufficient budget and accepts exact budget"
    );
}

void testPayloadByteCalculation() {
    std::size_t bytes = 999;

    const bool valid =
        realmatter::ParticlePool::calculatePayloadBytes(4096, bytes);

    check(
        valid && bytes == 4096u * 37u,
        "Payload byte calculation for 4096 slots"
    );

    bytes = 999;

    const bool overflow =
        realmatter::ParticlePool::calculatePayloadBytes(
            std::numeric_limits<std::size_t>::max(),
            bytes
        );

    check(
        !overflow && bytes == 0,
        "Payload byte calculation safely rejects overflow"
    );
}

void testCreateAndRead() {
    realmatter::ParticlePool pool(4);

    const auto handle = pool.create(
        10.0f, 20.0f,
        1.5f, -2.0f,
        3.0f, 7
    );

    realmatter::ParticleSnapshot particle;

    const bool read_ok =
        handle.has_value() &&
        pool.read(*handle, particle);

    check(
        read_ok &&
        particle.x == 10.0f &&
        particle.y == 20.0f &&
        particle.velocity_x == 1.5f &&
        particle.velocity_y == -2.0f &&
        particle.mass == 3.0f &&
        particle.material_id == 7,
        "Create particle and read its data"
    );
}

void testCapacityLimit() {
    realmatter::ParticlePool pool(1);

    const auto first = pool.create(
        0, 0, 0, 0, 1, 1
    );

    const auto second = pool.create(
        1, 1, 0, 0, 1, 1
    );

    check(
        first.has_value() &&
        !second.has_value() &&
        pool.stats().active == 1,
        "Pool refuses allocation beyond capacity"
    );
}

void testInvalidCreation() {
    realmatter::ParticlePool pool(4);

    const auto zero_mass = pool.create(
        0, 0, 0, 0, 0, 1
    );

    const auto negative_mass = pool.create(
        0, 0, 0, 0, -1, 1
    );

    const auto nan_position = pool.create(
        std::numeric_limits<float>::quiet_NaN(),
        0, 0, 0, 1, 1
    );

    check(
        !zero_mass &&
        !negative_mass &&
        !nan_position &&
        pool.stats().active == 0,
        "Invalid particle data is rejected"
    );
}

void testDestroyAndReuse() {
    realmatter::ParticlePool pool(1);

    const auto first = pool.create(
        0, 0, 0, 0, 1, 1
    );

    const bool destroyed =
        first.has_value() && pool.destroy(*first);

    const auto second = pool.create(
        2, 3, 0, 0, 2, 2
    );

    check(
        destroyed &&
        second.has_value() &&
        pool.stats().active == 1 &&
        pool.stats().available == 0,
        "Destroyed slot can be reused"
    );
}

void testStaleHandleRejected() {
    realmatter::ParticlePool pool(1);

    const auto old_handle = pool.create(
        0, 0, 0, 0, 1, 1
    );

    if (!old_handle) {
        check(false, "Stale handle protection");
        return;
    }

    pool.destroy(*old_handle);

    const auto new_handle = pool.create(
        1, 1, 0, 0, 1, 1
    );

    realmatter::ParticleSnapshot output;

    check(
        new_handle.has_value() &&
        !pool.read(*old_handle, output) &&
        pool.read(*new_handle, output),
        "Stale handle cannot access reused particle"
    );
}

void testUpdateValidation() {
    realmatter::ParticlePool pool(2);

    const auto handle = pool.create(
        0, 0, 0, 0, 1, 1
    );

    if (!handle) {
        check(false, "Particle update validation");
        return;
    }

    const bool valid_update = pool.setKinematics(
        *handle, 5, 6, 7, 8
    );

    const bool invalid_update = pool.setKinematics(
        *handle,
        std::numeric_limits<float>::infinity(),
        0, 0, 0
    );

    const bool valid_mass = pool.setMass(*handle, 4);
    const bool invalid_mass = pool.setMass(*handle, 0);

    realmatter::ParticleSnapshot output;
    const bool read_ok = pool.read(*handle, output);

    check(
        valid_update &&
        !invalid_update &&
        valid_mass &&
        !invalid_mass &&
        read_ok &&
        output.x == 5 &&
        output.y == 6 &&
        output.mass == 4,
        "Particle updates validate input"
    );
}

void testInvalidCapacity() {
    bool rejected = false;

    try {
        realmatter::ParticlePool pool(0);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }

    check(rejected, "Zero capacity is rejected");
}

}

int main() {
    std::cout << "REALMATTER PARTICLE POOL TESTS\n";

    testInitialCapacity();
    testMemoryAccounting();
    testMemoryBudgetGuard();
    testPayloadByteCalculation();
    testCreateAndRead();
    testCapacityLimit();
    testInvalidCreation();
    testDestroyAndReuse();
    testStaleHandleRejected();
    testUpdateValidation();
    testInvalidCapacity();

    std::cout << "\nFailures: " << failures << '\n';

    return failures == 0 ? 0 : 1;
}
