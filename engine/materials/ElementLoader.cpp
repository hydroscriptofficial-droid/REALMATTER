#include "materials/ElementLoader.hpp"
#include "simulation/SimulationWorld.hpp"
#include <cmath>

namespace rm::materials {

namespace {

bool isValidSpecNumbers(const ElementSpec& spec) noexcept {
    return std::isfinite(spec.x) &&
           std::isfinite(spec.y) &&
           std::isfinite(spec.vx) &&
           std::isfinite(spec.vy) &&
           std::isfinite(spec.mass) && spec.mass > 0.0f &&
           std::isfinite(spec.temperature) &&
           std::isfinite(spec.maxLife) && spec.maxLife >= 0.0f;
}

rm::particles::ParticleSlot buildActiveSlot(
    const ElementSpec& spec,
    const MaterialDef& resolvedMat) noexcept {
    rm::particles::ParticleSlot slot{};
    slot.x = spec.x;
    slot.y = spec.y;
    slot.vx = spec.vx;
    slot.vy = spec.vy;
    slot.mass = spec.mass;
    slot.temperature = spec.temperature;
    slot.life = 0.0f;
    slot.maxLife = (spec.maxLife > 0.0f) ? spec.maxLife : resolvedMat.defaultMaxLife;
    slot.material = spec.id;
    slot.flags = spec.particleFlags;
    slot.active = 1;
    return slot;
}

} // namespace

InstantLoadResult loadElementDirect(
    MaterialTable& table,
    rm::particles::ParticlePool& pool,
    const ElementSpec& spec) noexcept {
    InstantLoadResult res{};

    if (!isValidSpecNumbers(spec)) {
        res.poolError = rm::particles::PoolError::InvalidSlot;
        return res;
    }

    if (spec.registerMaterialFirst) {
        if (!table.setMaterial(spec.id, spec.material)) {
            res.poolError = rm::particles::PoolError::InvalidSlot;
            return res;
        }
    }

    const MaterialDef& resolvedMat = table.getMaterial(spec.id);
    res.materialReady = true;

    if (!spec.placeInWorld) {
        res.ok = true;
        return res;
    }

    const rm::particles::ParticleSlot slot = buildActiveSlot(spec, resolvedMat);
    rm::particles::PoolError err = rm::particles::PoolError::None;
    const rm::particles::SlotIndex idx = pool.spawn(slot, &err);

    res.slot = idx;
    res.poolError = err;
    res.ok = (idx != rm::particles::INVALID_SLOT && err == rm::particles::PoolError::None);
    return res;
}

InstantLoadResult loadElementImmediately(
    rm::simulation::SimulationWorld& world,
    const ElementSpec& spec) noexcept {
    InstantLoadResult res{};

    if (!world.isInitialized() || !isValidSpecNumbers(spec)) {
        res.poolError = rm::particles::PoolError::InvalidSlot;
        return res;
    }

    if (spec.registerMaterialFirst) {
        if (!world.registerMaterial(spec.id, spec.material)) {
            res.poolError = rm::particles::PoolError::InvalidSlot;
            return res;
        }
    }

    const MaterialDef& resolvedMat = world.materials().getMaterial(spec.id);
    res.materialReady = true;

    if (!spec.placeInWorld) {
        res.ok = true;
        return res;
    }

    const rm::particles::ParticleSlot slot = buildActiveSlot(spec, resolvedMat);
    rm::particles::PoolError err = rm::particles::PoolError::None;
    const rm::particles::SlotIndex idx = world.spawnParticle(slot, &err);

    res.slot = idx;
    res.poolError = err;
    res.ok = (idx != rm::particles::INVALID_SLOT && err == rm::particles::PoolError::None);
    return res;
}

bool setCanfallnableMaterial(
    rm::simulation::SimulationWorld& world,
    MaterialId id,
    bool canFall) noexcept {
    if (!world.isInitialized()) {
        return false;
    }
    return world.materialsMutable().setCanFall(id, canFall);
}

bool isCanfallnableMaterial(
    const rm::simulation::SimulationWorld& world,
    MaterialId id) noexcept {
    return world.materials().isCanFall(id);
}

InstantLoadResult spawnCanfallnableElement(
    rm::simulation::SimulationWorld& world,
    MaterialId id,
    float x,
    float y,
    float vx,
    float vy) noexcept {
    InstantLoadResult res{};
    if (!world.isInitialized()) {
        res.poolError = rm::particles::PoolError::InvalidSlot;
        return res;
    }

    (void)world.materialsMutable().setCanFall(id, true);
    ElementSpec spec{};
    spec.id = id;
    spec.x = x;
    spec.y = y;
    spec.vx = vx;
    spec.vy = vy;
    spec.registerMaterialFirst = false;
    spec.placeInWorld = true;
    return loadElementImmediately(world, spec);
}

std::size_t countCanfallnableActiveParticles(
    const rm::simulation::SimulationWorld& world) noexcept {
    if (!world.isInitialized()) {
        return 0;
    }
    std::size_t count = 0;
    const std::size_t cap = world.pool().capacity();
    for (std::size_t i = 0; i < cap; ++i) {
        const auto idx = static_cast<rm::particles::SlotIndex>(i);
        const rm::particles::ParticleSlot* p = world.pool().get(idx);
        if (p != nullptr && p->active != 0) {
            if (world.materials().isCanFall(p->material)) {
                ++count;
            }
        }
    }
    return count;
}

} // namespace rm::materials
