#pragma once

#include "simulation/SimulationWorld.hpp"
#include <cstddef>
#include <cstdint>

namespace rm::materials {

struct ReactionStats {
    std::size_t nuclearReactions{0};
    std::size_t chemicalReactions{0};
    std::size_t thermalReactions{0};
};

// ประมวลผลปฏิกิริยานิวเคลียร์ (proton/neutron + ธาตุกัมมันตรังสี), ปฏิกิริยาเคมี และปฏิกิริยาความร้อนของทุกธาตุ
ReactionStats processAllElementReactions(
    rm::simulation::SimulationWorld& world,
    float dt,
    std::uint64_t& rngState) noexcept;

} // namespace rm::materials
