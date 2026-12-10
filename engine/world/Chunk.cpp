#include "Chunk.hpp"

#include <cmath>

namespace realmatter {

Chunk::Chunk(std::uint32_t id)
    : id_(id) {}

void Chunk::simulate(double delta_seconds) {
    if (!std::isfinite(delta_seconds) ||
        delta_seconds <= 0.0) {
        return;
    }

    ++simulation_ticks_;
    simulated_seconds_ += delta_seconds;
}

std::uint32_t Chunk::id() const {
    return id_;
}

std::uint64_t Chunk::simulationTicks() const {
    return simulation_ticks_;
}

double Chunk::simulatedSeconds() const {
    return simulated_seconds_;
}

}
