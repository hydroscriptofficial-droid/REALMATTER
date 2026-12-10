#include "World.hpp"

#include <stdexcept>

namespace realmatter {

World::World() {
    for (std::size_t i = 0; i < CHUNK_COUNT; ++i) {
        chunks_[i] = Chunk(static_cast<std::uint32_t>(i));
    }
}

void World::simulateStep(double delta_seconds) {
    if (delta_seconds <= 0.0) {
        return;
    }

    // All eight chunks receive every world simulation step.
    for (Chunk& current_chunk : chunks_) {
        current_chunk.simulate(delta_seconds);
    }

    ++simulation_ticks_;
}

std::uint64_t World::simulationTicks() const {
    return simulation_ticks_;
}

const Chunk& World::chunk(std::size_t index) const {
    if (index >= CHUNK_COUNT) {
        throw std::out_of_range("Invalid chunk index");
    }

    return chunks_[index];
}

}
