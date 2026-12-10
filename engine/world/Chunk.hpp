#pragma once

#include <cstdint>

namespace realmatter {

class Chunk {
public:
    explicit Chunk(std::uint32_t id = 0);

    void simulate(double delta_seconds);

    std::uint32_t id() const;
    std::uint64_t simulationTicks() const;
    double simulatedSeconds() const;

private:
    std::uint32_t id_;
    std::uint64_t simulation_ticks_ = 0;
    double simulated_seconds_ = 0.0;
};

}
