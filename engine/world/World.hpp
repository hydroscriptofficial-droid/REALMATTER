#pragma once

#include "Chunk.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace realmatter {

class World {
public:
    static constexpr std::size_t CHUNK_COUNT = 8;

    World();

    void simulateStep(double delta_seconds);

    std::uint64_t simulationTicks() const;

    const Chunk& chunk(std::size_t index) const;

    static constexpr std::size_t chunkCount() {
        return CHUNK_COUNT;
    }

private:
    std::array<Chunk, CHUNK_COUNT> chunks_;
    std::uint64_t simulation_ticks_ = 0;
};

}
