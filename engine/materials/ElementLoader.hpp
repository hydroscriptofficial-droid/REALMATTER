#pragma once

#include "materials/MaterialTable.hpp"
#include "particles/ParticlePool.hpp"
#include <cstddef>
#include <cstdint>

namespace rm::simulation {
class SimulationWorld;
} // namespace rm::simulation

namespace rm::materials {

struct ElementSpec {
    MaterialId id{DEFAULT_MATERIAL_ID};
    MaterialDef material{};
    float x{0.0f};
    float y{0.0f};
    float vx{0.0f};
    float vy{0.0f};
    float mass{1.0f};
    float temperature{293.15f};
    float maxLife{0.0f};
    rm::particles::ParticleFlags particleFlags{0};
    bool registerMaterialFirst{true};
    bool placeInWorld{true};
};

struct InstantLoadResult {
    bool ok{false};
    bool materialReady{false};
    rm::particles::SlotIndex slot{rm::particles::INVALID_SLOT};
    rm::particles::PoolError poolError{rm::particles::PoolError::None};
};

InstantLoadResult loadElementImmediately(
    rm::simulation::SimulationWorld& world,
    const ElementSpec& spec) noexcept;

InstantLoadResult loadElementDirect(
    MaterialTable& table,
    rm::particles::ParticlePool& pool,
    const ElementSpec& spec) noexcept;

bool setCanfallnableMaterial(
    rm::simulation::SimulationWorld& world,
    MaterialId id,
    bool canFall) noexcept;

bool isCanfallnableMaterial(
    const rm::simulation::SimulationWorld& world,
    MaterialId id) noexcept;

InstantLoadResult spawnCanfallnableElement(
    rm::simulation::SimulationWorld& world,
    MaterialId id,
    float x,
    float y,
    float vx = 0.0f,
    float vy = 0.0f) noexcept;

std::size_t countCanfallnableActiveParticles(
    const rm::simulation::SimulationWorld& world) noexcept;

} // namespace rm::materials
