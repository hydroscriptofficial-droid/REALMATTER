#include "simulation/SimulationWorld.hpp"
#include "core/Version.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace rm::simulation {

namespace {
constexpr std::size_t kMaxNeighborQuery = 128;

float nextUnitRandom01(std::uint64_t& state) noexcept {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    const std::uint32_t bits = static_cast<std::uint32_t>(state >> 40);
    return static_cast<float>(bits) / static_cast<float>(0x00FFFFFFu + 1u);
}
} // namespace

SimulationWorld::SimulationWorld() noexcept
    : pool_(0), runner_(StepConfig{}) {}

bool SimulationWorld::isValidStreamConfig(const StreamPressureConfig& stream) noexcept {
    return std::isfinite(stream.centerX) &&
           std::isfinite(stream.centerY) &&
           std::isfinite(stream.radius) && stream.radius > 0.0f &&
           std::isfinite(stream.pressureX) &&
           std::isfinite(stream.pressureY);
}

bool SimulationWorld::isValidAirConfig(const AirPressureConfig& air) noexcept {
    return std::isfinite(air.ambientPressure) &&
           std::isfinite(air.pressureX) &&
           std::isfinite(air.pressureY) &&
           std::isfinite(air.centerX) &&
           std::isfinite(air.centerY) &&
           std::isfinite(air.radius) && air.radius > 0.0f &&
           std::isfinite(air.radialPressure);
}

bool SimulationWorld::isValidWorldConfig(const WorldConfig& cfg) noexcept {
    if (!std::isfinite(cfg.width) || cfg.width <= 0.0f) {
        return false;
    }
    if (!std::isfinite(cfg.height) || cfg.height <= 0.0f) {
        return false;
    }
    if (!std::isfinite(cfg.cellSize) || cfg.cellSize <= 0.0f) {
        return false;
    }
    if (cfg.maxCellCapacity == 0) {
        return false;
    }
    if (!std::isfinite(cfg.gravityY) || !std::isfinite(cfg.ambientTemperature)) {
        return false;
    }
    if (!std::isfinite(cfg.thermalExchangeRadius) || cfg.thermalExchangeRadius < 0.0f) {
        return false;
    }
    if (cfg.maxParticles == 0) {
        return false;
    }
    if (!isValidStreamConfig(cfg.streamPressure) || !isValidAirConfig(cfg.airPressure)) {
        return false;
    }
    return true;
}

bool SimulationWorld::isImmovableWall(const rm::materials::MaterialDef& mat) const noexcept {
    return (mat.phase == rm::materials::MaterialPhase::Wall) ||
           ((mat.flags & rm::materials::MAT_FLAG_WALL) != 0) ||
           ((mat.flags & rm::materials::MAT_FLAG_STATIC) != 0);
}

WorldError SimulationWorld::initialize(const WorldConfig& config) noexcept {
    if (!isValidWorldConfig(config)) {
        lastError_ = WorldError::InvalidConfig;
        return lastError_;
    }

    rm::grid::SpatialGrid nextGrid;
    const rm::grid::GridError gridErr =
        nextGrid.configure(config.width, config.height, config.cellSize, config.maxCellCapacity);
    if (gridErr != rm::grid::GridError::None) {
        lastError_ = (gridErr == rm::grid::GridError::ArithmeticOverflow)
                         ? WorldError::ArithmeticOverflow
                         : WorldError::GridError;
        return lastError_;
    }

    rm::particles::ParticlePool nextPool(config.payloadBudgetBytes);
    const rm::particles::PoolError poolErr = nextPool.reserve(config.maxParticles);
    if (poolErr != rm::particles::PoolError::None) {
        lastError_ = (poolErr == rm::particles::PoolError::ArithmeticOverflow)
                         ? WorldError::ArithmeticOverflow
                         : WorldError::PoolError;
        return lastError_;
    }

    StepRunner nextRunner;
    if (!nextRunner.setConfig(config.stepConfig)) {
        lastError_ = WorldError::InvalidConfig;
        return lastError_;
    }

    config_ = config;
    grid_ = std::move(nextGrid);
    pool_ = std::move(nextPool);
    runner_ = nextRunner;
    undoStack_.clear();
    redoStack_.clear();
    totalFixedSteps_ = 0;
    totalExpiredParticles_ = 0;
    totalQueryTruncations_ = 0;
    totalThermalInteractions_ = 0;
    totalCollisions_ = 0;
    totalTransitions_ = 0;
    totalDecays_ = 0;
    totalStreamImpulses_ = 0;
    totalAirPressureImpulses_ = 0;
    totalPushedFallable_ = 0;
    totalElectricInteractions_ = 0;
    totalLatentHeatDelta_ = 0.0;
    lastStepQueryTruncations_ = 0;
    lastStepInteractions_ = 0;
    lastStepCollisions_ = 0;
    lastStepTransitions_ = 0;
    lastStepDecays_ = 0;
    lastStepStreamImpulses_ = 0;
    lastStepAirPressureImpulses_ = 0;
    lastStepPushedFallable_ = 0;
    lastStepElectricInteractions_ = 0;
    lastStepLatentHeatDelta_ = 0.0f;
    lastError_ = WorldError::None;
    initialized_ = true;
    rebuildSpatialGrid();
    return WorldError::None;
}

void SimulationWorld::clearParticles() noexcept {
    pool_.clear();
    grid_.clear();
}

bool SimulationWorld::registerMaterial(
    rm::materials::MaterialId id,
    const rm::materials::MaterialDef& def) noexcept {
    return materials_.setMaterial(id, def);
}

const rm::materials::MaterialTable& SimulationWorld::materials() const noexcept {
    return materials_;
}

rm::materials::MaterialTable& SimulationWorld::materialsMutable() noexcept {
    return materials_;
}

rm::particles::SlotIndex SimulationWorld::spawnParticle(
    const rm::particles::ParticleSlot& initialState,
    rm::particles::PoolError* outPoolError) noexcept {
    if (!initialized_) {
        if (outPoolError != nullptr) {
            *outPoolError = rm::particles::PoolError::CapacityExceeded;
        }
        return rm::particles::INVALID_SLOT;
    }

    rm::particles::ParticleSlot slot = initialState;
    if (slot.maxLife <= 0.0f) {
        const rm::materials::MaterialDef& mat = materials_.getMaterial(slot.material);
        if (mat.defaultMaxLife > 0.0f) {
            slot.maxLife = mat.defaultMaxLife;
        }
    }
    return pool_.spawn(slot, outPoolError);
}

bool SimulationWorld::destroyParticle(rm::particles::SlotIndex index) noexcept {
    if (!initialized_) {
        return false;
    }
    return pool_.destroy(index);
}

bool SimulationWorld::setGravityY(float gravityY) noexcept {
    if (!std::isfinite(gravityY)) {
        lastError_ = WorldError::InvalidConfig;
        return false;
    }
    config_.gravityY = gravityY;
    lastError_ = WorldError::None;
    return true;
}

float SimulationWorld::gravityY() const noexcept {
    return config_.gravityY;
}

bool SimulationWorld::setStreamPressure(const StreamPressureConfig& stream) noexcept {
    if (!isValidStreamConfig(stream)) {
        lastError_ = WorldError::InvalidConfig;
        return false;
    }
    config_.streamPressure = stream;
    lastError_ = WorldError::None;
    return true;
}

const StreamPressureConfig& SimulationWorld::streamPressure() const noexcept {
    return config_.streamPressure;
}

std::size_t SimulationWorld::applyStreamImpulse(
    float centerX,
    float centerY,
    float radius,
    float impulseX,
    float impulseY,
    bool falloffWithDistance) noexcept {
    if (!initialized_ ||
        !std::isfinite(centerX) || !std::isfinite(centerY) ||
        !std::isfinite(radius) || radius <= 0.0f ||
        !std::isfinite(impulseX) || !std::isfinite(impulseY)) {
        return 0;
    }

    const float radiusSq = radius * radius;
    std::size_t affected = 0;
    const std::size_t cap = pool_.capacity();
    for (std::size_t i = 0; i < cap; ++i) {
        const auto idx = static_cast<rm::particles::SlotIndex>(i);
        rm::particles::ParticleSlot* p = pool_.getMutable(idx);
        if (p == nullptr || p->active == 0) {
            continue;
        }
        const rm::materials::MaterialDef& mat = materials_.getMaterial(p->material);
        if (isImmovableWall(mat)) {
            continue;
        }

        const float dx = p->x - centerX;
        const float dy = p->y - centerY;
        const float distSq = dx * dx + dy * dy;
        if (distSq > radiusSq) {
            continue;
        }

        float factor = 1.0f;
        if (falloffWithDistance) {
            const float dist = std::sqrt(distSq);
            factor = std::max(0.0f, 1.0f - (dist / radius));
        }

        const bool canFall = (mat.flags & rm::materials::MAT_FLAG_CAN_FALL) != 0;
        const float fallBoost = canFall ? 1.35f : 1.0f;
        const float invMass = (p->mass > 1e-5f) ? (1.0f / p->mass) : 1.0f;
        p->vx += impulseX * factor * fallBoost * invMass;
        p->vy += impulseY * factor * fallBoost * invMass;
        ++affected;
        ++totalStreamImpulses_;
        if (canFall) {
            ++totalPushedFallable_;
            ++lastStepPushedFallable_;
        }
    }
    return affected;
}

bool SimulationWorld::setAirPressure(const AirPressureConfig& air) noexcept {
    if (!isValidAirConfig(air)) {
        lastError_ = WorldError::InvalidConfig;
        return false;
    }
    config_.airPressure = air;
    lastError_ = WorldError::None;
    return true;
}

const AirPressureConfig& SimulationWorld::airPressure() const noexcept {
    return config_.airPressure;
}

float SimulationWorld::sampleAirPressureAt(float x, float y) const noexcept {
    const AirPressureConfig& air = config_.airPressure;
    float p = air.ambientPressure;
    if (!air.enabled || air.radius <= 0.0f || !std::isfinite(x) || !std::isfinite(y)) {
        return p;
    }

    const float dx = x - air.centerX;
    const float dy = y - air.centerY;
    const float distSq = dx * dx + dy * dy;
    const float radSq = air.radius * air.radius;
    if (distSq <= radSq) {
        float factor = 1.0f;
        if (air.falloffWithDistance) {
            factor = std::max(0.0f, 1.0f - (std::sqrt(distSq) / air.radius));
        }
        p += air.radialPressure * factor;
    }
    return p;
}

bool SimulationWorld::saveUndoPoint() {
    if (!initialized_) {
        return false;
    }
    WorldSnapshot snap{};
    if (!captureSnapshot(snap)) {
        return false;
    }
    if (config_.maxUndoHistory > 0 && undoStack_.size() >= config_.maxUndoHistory) {
        undoStack_.erase(undoStack_.begin());
    }
    undoStack_.push_back(std::move(snap));
    redoStack_.clear();
    return true;
}

WorldError SimulationWorld::undo() {
    if (!initialized_) {
        lastError_ = WorldError::NotInitialized;
        return lastError_;
    }
    if (undoStack_.empty()) {
        lastError_ = WorldError::HistoryEmpty;
        return lastError_;
    }

    WorldSnapshot target = std::move(undoStack_.back());
    undoStack_.pop_back();
    const WorldError err = restoreSnapshot(target);
    if (err == WorldError::None) {
        if (config_.maxUndoHistory > 0 && redoStack_.size() >= config_.maxUndoHistory) {
            redoStack_.erase(redoStack_.begin());
        }
        redoStack_.push_back(std::move(target));
    }
    return err;
}

WorldError SimulationWorld::redo() {
    if (!initialized_) {
        lastError_ = WorldError::NotInitialized;
        return lastError_;
    }
    if (redoStack_.empty()) {
        lastError_ = WorldError::HistoryEmpty;
        return lastError_;
    }

    WorldSnapshot target = std::move(redoStack_.back());
    redoStack_.pop_back();
    const WorldError err = restoreSnapshot(target);
    if (err == WorldError::None) {
        if (config_.maxUndoHistory > 0 && undoStack_.size() >= config_.maxUndoHistory) {
            undoStack_.erase(undoStack_.begin());
        }
        undoStack_.push_back(std::move(target));
    }
    return err;
}

bool SimulationWorld::canUndo() const noexcept {
    return initialized_ && !undoStack_.empty();
}

bool SimulationWorld::canRedo() const noexcept {
    return initialized_ && !redoStack_.empty();
}

void SimulationWorld::clearHistory() noexcept {
    undoStack_.clear();
    redoStack_.clear();
}

void SimulationWorld::rebuildSpatialGrid() noexcept {
    grid_.clear();
    const std::size_t cap = pool_.capacity();
    for (std::size_t i = 0; i < cap; ++i) {
        const auto idx = static_cast<rm::particles::SlotIndex>(i);
        const rm::particles::ParticleSlot* p = pool_.get(idx);
        if (p != nullptr && p->active != 0) {
            (void)grid_.insert(p->x, p->y, idx);
        }
    }
}

void SimulationWorld::applyStreamPressureField(
    float dt,
    std::size_t& impulseCount,
    std::size_t& pushedFallable) noexcept {
    impulseCount = 0;
    pushedFallable = 0;
    const StreamPressureConfig& sp = config_.streamPressure;
    if (!sp.enabled || sp.radius <= 0.0f) {
        return;
    }

    const std::size_t beforeFallable = totalPushedFallable_;
    const std::size_t hits = applyStreamImpulse(
        sp.centerX,
        sp.centerY,
        sp.radius,
        sp.pressureX * dt,
        sp.pressureY * dt,
        sp.falloffWithDistance);
    impulseCount += hits;
    pushedFallable += (totalPushedFallable_ - beforeFallable);
}

void SimulationWorld::applyAirPressureField(
    float dt,
    std::size_t& impulseCount,
    std::size_t& pushedFallable) noexcept {
    impulseCount = 0;
    pushedFallable = 0;
    const AirPressureConfig& air = config_.airPressure;
    if (!air.enabled || air.radius <= 0.0f) {
        return;
    }

    const float radSq = air.radius * air.radius;
    const std::size_t cap = pool_.capacity();
    for (std::size_t i = 0; i < cap; ++i) {
        const auto idx = static_cast<rm::particles::SlotIndex>(i);
        rm::particles::ParticleSlot* p = pool_.getMutable(idx);
        if (p == nullptr || p->active == 0) {
            continue;
        }
        const rm::materials::MaterialDef& mat = materials_.getMaterial(p->material);
        if (isImmovableWall(mat)) {
            continue;
        }

        const float dx = p->x - air.centerX;
        const float dy = p->y - air.centerY;
        const float distSq = dx * dx + dy * dy;
        if (distSq > radSq) {
            continue;
        }

        float factor = 1.0f;
        if (air.falloffWithDistance) {
            const float dist = std::sqrt(distSq);
            factor = std::max(0.0f, 1.0f - (dist / air.radius));
        }

        float dirX = air.pressureX;
        float dirY = air.pressureY;
        if (air.radialPressure != 0.0f) {
            const float dist = std::sqrt(distSq);
            if (dist > 1e-5f) {
                dirX += (dx / dist) * air.radialPressure;
                dirY += (dy / dist) * air.radialPressure;
            }
        }

        const bool canFall = (mat.flags & rm::materials::MAT_FLAG_CAN_FALL) != 0;
        const float fallBoost = canFall ? 1.5f : 1.0f;
        const float invMass = (p->mass > 1e-5f) ? (1.0f / p->mass) : 1.0f;

        p->vx += dirX * factor * fallBoost * dt * invMass;
        p->vy += dirY * factor * fallBoost * dt * invMass;
        ++impulseCount;
        ++totalAirPressureImpulses_;
        if (canFall) {
            ++pushedFallable;
            ++totalPushedFallable_;
        }
    }
}

void SimulationWorld::applyElectricInteractions(
    float dt,
    std::size_t& interactionCount,
    std::size_t& truncations) noexcept {
    interactionCount = 0;
    if (!config_.enableElectric || !grid_.isConfigured()) {
        return;
    }

    const float rad = std::max(config_.thermalExchangeRadius, 8.0f);
    const float radSq = rad * rad;
    const std::size_t cap = pool_.capacity();
    rm::particles::SlotIndex neighbors[kMaxNeighborQuery]{};

    for (std::size_t i = 0; i < cap; ++i) {
        const auto idx = static_cast<rm::particles::SlotIndex>(i);
        rm::particles::ParticleSlot* a = pool_.getMutable(idx);
        if (a == nullptr || a->active == 0) {
            continue;
        }

        const rm::materials::MaterialDef& matA = materials_.getMaterial(a->material);
        const bool elecA = (matA.flags & rm::materials::MAT_FLAG_ELECTRIC) != 0 &&
                         (matA.electricCharge != 0.0f || matA.electricConductivity > 0.0f);
        if (!elecA) {
            continue;
        }

        const std::size_t found = grid_.queryRadius(a->x, a->y, rad, neighbors, kMaxNeighborQuery);
        if (grid_.wasLastQueryTruncated()) {
            ++truncations;
            ++totalQueryTruncations_;
        }

        for (std::size_t n = 0; n < found; ++n) {
            const rm::particles::SlotIndex nIdx = neighbors[n];
            if (nIdx <= idx) {
                continue;
            }
            rm::particles::ParticleSlot* b = pool_.getMutable(nIdx);
            if (b == nullptr || b->active == 0) {
                continue;
            }

            const rm::materials::MaterialDef& matB = materials_.getMaterial(b->material);
            const bool elecB = (matB.flags & rm::materials::MAT_FLAG_ELECTRIC) != 0 &&
                             (matB.electricCharge != 0.0f || matB.electricConductivity > 0.0f);
            if (!elecB) {
                continue;
            }

            const float dx = b->x - a->x;
            const float dy = b->y - a->y;
            const float distSq = dx * dx + dy * dy;
            if (distSq > radSq) {
                continue;
            }

            const float dist = std::max(1.0f, std::sqrt(distSq));
            const float nx = dx / dist;
            const float ny = dy / dist;
            const float force = (matA.electricCharge * matB.electricCharge * 40.0f) / (dist * 0.25f + 1.0f);

            if (!isImmovableWall(matA) && a->mass > 1e-5f) {
                a->vx -= (nx * force * dt) / a->mass;
                a->vy -= (ny * force * dt) / a->mass;
            }
            if (!isImmovableWall(matB) && b->mass > 1e-5f) {
                b->vx += (nx * force * dt) / b->mass;
                b->vy += (ny * force * dt) / b->mass;
            }

            ++interactionCount;
            ++totalElectricInteractions_;
        }
    }
}

void SimulationWorld::applyThermalInteractions(
    float dt,
    std::size_t& interactionCount,
    std::size_t& truncations) noexcept {
    interactionCount = 0;
    if (!grid_.isConfigured() || config_.thermalExchangeRadius <= 0.0f) {
        return;
    }

    const std::size_t cap = pool_.capacity();
    rm::particles::SlotIndex neighbors[kMaxNeighborQuery]{};
    const float radiusSq = config_.thermalExchangeRadius * config_.thermalExchangeRadius;

    for (std::size_t i = 0; i < cap; ++i) {
        const auto idx = static_cast<rm::particles::SlotIndex>(i);
        rm::particles::ParticleSlot* a = pool_.getMutable(idx);
        if (a == nullptr || a->active == 0) {
            continue;
        }

        const rm::materials::MaterialDef& matA = materials_.getMaterial(a->material);
        const bool canConductA = (matA.flags & rm::materials::MAT_FLAG_THERMAL_CONDUCTIVE) != 0 &&
                                 matA.conductivity > 0.0f;

        if ((matA.flags & rm::materials::MAT_FLAG_AMBIENT_COOLING) != 0 && matA.ambientCooling > 0.0f) {
            const float coolRate = std::min(1.0f, matA.ambientCooling * dt);
            a->temperature += (config_.ambientTemperature - a->temperature) * coolRate;
        }

        if (!canConductA) {
            continue;
        }

        const std::size_t found = grid_.queryRadius(
            a->x, a->y, config_.thermalExchangeRadius, neighbors, kMaxNeighborQuery);
        if (grid_.wasLastQueryTruncated()) {
            ++truncations;
            ++totalQueryTruncations_;
        }

        for (std::size_t n = 0; n < found; ++n) {
            const rm::particles::SlotIndex nIdx = neighbors[n];
            if (nIdx <= idx) {
                continue;
            }
            rm::particles::ParticleSlot* b = pool_.getMutable(nIdx);
            if (b == nullptr || b->active == 0) {
                continue;
            }

            const float dx = b->x - a->x;
            const float dy = b->y - a->y;
            const float distSq = dx * dx + dy * dy;
            if (distSq > radiusSq) {
                continue;
            }

            const rm::materials::MaterialDef& matB = materials_.getMaterial(b->material);
            const bool canConductB = (matB.flags & rm::materials::MAT_FLAG_THERMAL_CONDUCTIVE) != 0 &&
                                     matB.conductivity > 0.0f;
            if (!canConductB) {
                continue;
            }

            const float coupling = std::min(matA.conductivity, matB.conductivity);
            const float alpha = std::min(0.5f, coupling * dt);
            const float deltaTemp = (b->temperature - a->temperature) * alpha;
            a->temperature += deltaTemp;
            b->temperature -= deltaTemp;
            ++interactionCount;
            ++totalThermalInteractions_;
        }
    }
}

void SimulationWorld::applyPairwiseCollisions(
    std::size_t& collisionCount,
    std::size_t& truncations) noexcept {
    collisionCount = 0;
    if (!config_.enableCollisions || !grid_.isConfigured()) {
        return;
    }

    const std::size_t cap = pool_.capacity();
    rm::particles::SlotIndex neighbors[kMaxNeighborQuery]{};

    for (std::size_t i = 0; i < cap; ++i) {
        const auto idx = static_cast<rm::particles::SlotIndex>(i);
        rm::particles::ParticleSlot* a = pool_.getMutable(idx);
        if (a == nullptr || a->active == 0) {
            continue;
        }

        const rm::materials::MaterialDef& matA = materials_.getMaterial(a->material);
        const bool staticA = isImmovableWall(matA);
        const float radA = std::max(0.0f, matA.collisionRadius);
        if (radA <= 0.0f) {
            continue;
        }

        const float queryRad = std::max(radA * 2.0f, config_.thermalExchangeRadius);
        const std::size_t found = grid_.queryRadius(a->x, a->y, queryRad, neighbors, kMaxNeighborQuery);
        if (grid_.wasLastQueryTruncated()) {
            ++truncations;
            ++totalQueryTruncations_;
        }

        for (std::size_t n = 0; n < found; ++n) {
            const rm::particles::SlotIndex nIdx = neighbors[n];
            if (nIdx <= idx) {
                continue;
            }

            rm::particles::ParticleSlot* b = pool_.getMutable(nIdx);
            if (b == nullptr || b->active == 0) {
                continue;
            }

            const rm::materials::MaterialDef& matB = materials_.getMaterial(b->material);
            const bool staticB = isImmovableWall(matB);
            if (staticA && staticB) {
                continue;
            }

            const float radB = std::max(0.0f, matB.collisionRadius);
            const float minDist = radA + radB;
            if (minDist <= 0.0f) {
                continue;
            }

            float dx = b->x - a->x;
            float dy = b->y - a->y;
            const float distSq = dx * dx + dy * dy;
            if (distSq >= minDist * minDist) {
                continue;
            }

            float dist = std::sqrt(distSq);
            float nx = 1.0f;
            float ny = 0.0f;
            if (dist > 1e-6f) {
                nx = dx / dist;
                ny = dy / dist;
            } else {
                dist = 0.0f;
            }

            const float overlap = minDist - dist;
            const float massA = (staticA || a->mass <= 1e-6f) ? 0.0f : a->mass;
            const float massB = (staticB || b->mass <= 1e-6f) ? 0.0f : b->mass;
            const float invMassA = (massA > 0.0f) ? (1.0f / massA) : 0.0f;
            const float invMassB = (massB > 0.0f) ? (1.0f / massB) : 0.0f;
            const float invMassSum = invMassA + invMassB;
            if (invMassSum <= 0.0f) {
                continue;
            }

            const float corrA = overlap * (invMassA / invMassSum);
            const float corrB = overlap * (invMassB / invMassSum);
            if (!staticA) {
                a->x -= nx * corrA;
                a->y -= ny * corrA;
            }
            if (!staticB) {
                b->x += nx * corrB;
                b->y += ny * corrB;
            }

            const float rvx = b->vx - a->vx;
            const float rvy = b->vy - a->vy;
            const float velAlongNormal = rvx * nx + rvy * ny;
            if (velAlongNormal < 0.0f) {
                const float e = std::min(matA.restitution, matB.restitution);
                const float j = (-(1.0f + e) * velAlongNormal) / invMassSum;
                const float impulseX = j * nx;
                const float impulseY = j * ny;

                if (!staticA) {
                    a->vx -= impulseX * invMassA;
                    a->vy -= impulseY * invMassA;
                }
                if (!staticB) {
                    b->vx += impulseX * invMassB;
                    b->vy += impulseY * invMassB;
                }
            }

            ++collisionCount;
            ++totalCollisions_;
        }
    }
}

void SimulationWorld::applyMaterialTransitions(
    float dt,
    std::size_t& transitionCount,
    std::size_t& decayCount,
    float& latentHeatDelta) noexcept {
    transitionCount = 0;
    decayCount = 0;
    latentHeatDelta = 0.0f;
    if (!config_.enableTransitions) {
        return;
    }

    const std::size_t cap = pool_.capacity();
    for (std::size_t i = 0; i < cap; ++i) {
        const auto idx = static_cast<rm::particles::SlotIndex>(i);
        rm::particles::ParticleSlot* p = pool_.getMutable(idx);
        if (p == nullptr || p->active == 0) {
            continue;
        }

        const rm::materials::MaterialDef& mat = materials_.getMaterial(p->material);
        const bool canMelt = (mat.flags & rm::materials::MAT_FLAG_MELTABLE) != 0 &&
                             p->temperature >= mat.meltTemperature &&
                             mat.meltToMaterial != p->material;
        if (canMelt) {
            p->material = mat.meltToMaterial;
            if (std::isfinite(mat.latentHeatMelt) && mat.latentHeatMelt > 0.0f) {
                p->temperature -= mat.latentHeatMelt;
                latentHeatDelta -= mat.latentHeatMelt;
                totalLatentHeatDelta_ -= static_cast<double>(mat.latentHeatMelt);
            }
            ++transitionCount;
            ++totalTransitions_;
            continue;
        }

        const bool canFreeze = (mat.flags & rm::materials::MAT_FLAG_FREEZABLE) != 0 &&
                               p->temperature <= mat.freezeTemperature &&
                               mat.freezeToMaterial != p->material;
        if (canFreeze) {
            p->material = mat.freezeToMaterial;
            if (std::isfinite(mat.latentHeatFreeze) && mat.latentHeatFreeze > 0.0f) {
                p->temperature += mat.latentHeatFreeze;
                latentHeatDelta += mat.latentHeatFreeze;
                totalLatentHeatDelta_ += static_cast<double>(mat.latentHeatFreeze);
            }
            ++transitionCount;
            ++totalTransitions_;
            continue;
        }

        const bool isRadioactive =
            (mat.phase == rm::materials::MaterialPhase::Radioactive) ||
            ((mat.flags & rm::materials::MAT_FLAG_RADIOACTIVE) != 0);
        if (isRadioactive && mat.decayRate > 0.0f) {
            const float stepProb = std::min(1.0f, mat.decayRate * dt);
            const float r = nextUnitRandom01(rngState_);
            if (r < stepProb && mat.decayToMaterial != p->material) {
                p->material = mat.decayToMaterial;
                if (std::isfinite(mat.decayHeatRelease) && mat.decayHeatRelease > 0.0f) {
                    p->temperature += mat.decayHeatRelease;
                    latentHeatDelta += mat.decayHeatRelease;
                    totalLatentHeatDelta_ += static_cast<double>(mat.decayHeatRelease);
                }
                ++decayCount;
                ++totalDecays_;
            }
        }
    }
}

void SimulationWorld::applySingleFixedStep(float dt, std::size_t& expiredCount) noexcept {
    lastStepPushedFallable_ = 0;

    const std::size_t cap = pool_.capacity();
    for (std::size_t i = 0; i < cap; ++i) {
        const auto idx = static_cast<rm::particles::SlotIndex>(i);
        rm::particles::ParticleSlot* p = pool_.getMutable(idx);
        if (p == nullptr || p->active == 0) {
            continue;
        }

        if (p->maxLife > 0.0f) {
            p->life += dt;
            if (p->life >= p->maxLife) {
                if (pool_.destroy(idx)) {
                    ++expiredCount;
                    ++totalExpiredParticles_;
                }
                continue;
            }
        }

        const rm::materials::MaterialDef& mat = materials_.getMaterial(p->material);
        const bool isStatic = isImmovableWall(mat);

        if (!isStatic) {
            p->vy += (config_.gravityY * mat.gravityScale) * dt;

            if (mat.phase == rm::materials::MaterialPhase::Gas && mat.spreadForce > 0.0f) {
                const float jitter = (nextUnitRandom01(rngState_) * 2.0f - 1.0f) * mat.spreadForce * dt;
                p->vx += jitter;
            } else if (mat.phase == rm::materials::MaterialPhase::Liquid && mat.spreadForce > 0.0f) {
                const float sidePush = (nextUnitRandom01(rngState_) * 2.0f - 1.0f) * mat.spreadForce * 0.25f * dt;
                p->vx += sidePush;
            }

            if (mat.drag > 0.0f) {
                const float damping = std::max(0.0f, 1.0f - mat.drag * dt);
                p->vx *= damping;
                p->vy *= damping;
            }

            p->x += p->vx * dt;
            p->y += p->vy * dt;

            const bool outOfBounds = (p->x < 0.0f || p->x > config_.width ||
                                      p->y < 0.0f || p->y > config_.height);
            if (outOfBounds) {
                if (config_.boundsMode == WorldBoundsMode::DestroyOnExit) {
                    if (pool_.destroy(idx)) {
                        ++expiredCount;
                        ++totalExpiredParticles_;
                    }
                    continue;
                }

                if (p->x < 0.0f) {
                    p->x = 0.0f;
                    if (p->vx < 0.0f) {
                        p->vx = -p->vx * mat.restitution;
                    }
                } else if (p->x > config_.width) {
                    p->x = config_.width;
                    if (p->vx > 0.0f) {
                        p->vx = -p->vx * mat.restitution;
                    }
                }

                if (p->y < 0.0f) {
                    p->y = 0.0f;
                    if (p->vy < 0.0f) {
                        p->vy = -p->vy * mat.restitution;
                    }
                } else if (p->y > config_.height) {
                    p->y = config_.height;
                    if (p->vy > 0.0f) {
                        p->vy = -p->vy * mat.restitution;
                    }
                }
            }
        }
    }

    lastStepQueryTruncations_ = 0;
    lastStepStreamImpulses_ = 0;
    lastStepAirPressureImpulses_ = 0;
    lastStepElectricInteractions_ = 0;
    applyStreamPressureField(dt, lastStepStreamImpulses_, lastStepPushedFallable_);
    applyAirPressureField(dt, lastStepAirPressureImpulses_, lastStepPushedFallable_);
    rebuildSpatialGrid();
    applyElectricInteractions(dt, lastStepElectricInteractions_, lastStepQueryTruncations_);
    applyThermalInteractions(dt, lastStepInteractions_, lastStepQueryTruncations_);
    applyPairwiseCollisions(lastStepCollisions_, lastStepQueryTruncations_);
    applyMaterialTransitions(dt, lastStepTransitions_, lastStepDecays_, lastStepLatentHeatDelta_);
    ++totalFixedSteps_;
}

void SimulationWorld::stepFixed(double fixedDt) noexcept {
    if (!initialized_ || fixedDt <= 0.0) {
        return;
    }
    std::size_t expired = 0;
    applySingleFixedStep(static_cast<float>(fixedDt), expired);
}

StepStats SimulationWorld::update(double frameDeltaSeconds) noexcept {
    StepStats stats{};
    if (!initialized_) {
        stats.activeParticles = pool_.activeCount();
        return stats;
    }

    std::size_t expiredTotal = 0;
    const StepResult res = runner_.advance(frameDeltaSeconds, [&](double dt) {
        std::size_t expiredInStep = 0;
        applySingleFixedStep(static_cast<float>(dt), expiredInStep);
        expiredTotal += expiredInStep;
    });

    stats.substepsExecuted = res.stepsExecuted;
    stats.activeParticles = pool_.activeCount();
    stats.expiredThisFrame = expiredTotal;
    stats.indexedParticlesLastStep = grid_.totalInsertedThisStep();
    stats.droppedGridInsertsLastStep = grid_.droppedInsertsThisStep();
    stats.queryTruncationsLastStep = lastStepQueryTruncations_;
    stats.thermalInteractionsLastStep = lastStepInteractions_;
    stats.collisionsLastStep = lastStepCollisions_;
    stats.transitionsLastStep = lastStepTransitions_;
    stats.decaysLastStep = lastStepDecays_;
    stats.streamImpulsesLastStep = lastStepStreamImpulses_;
    stats.airPressureImpulsesLastStep = lastStepAirPressureImpulses_;
    stats.pushedFallableLastStep = lastStepPushedFallable_;
    stats.electricInteractionsLastStep = lastStepElectricInteractions_;
    stats.latentHeatDeltaLastStep = lastStepLatentHeatDelta_;
    stats.clampedFrameDelta = res.clampedFrameDelta;
    stats.hitSubstepCap = res.hitSubstepCap;
    return stats;
}

bool SimulationWorld::captureSnapshot(WorldSnapshot& outSnapshot) const {
    if (!initialized_) {
        return false;
    }
    const rm::core::EngineVersion ver = rm::core::getEngineVersion();
    std::vector<rm::particles::ParticleSlot> rawSlots;
    std::size_t active = 0;
    if (!pool_.exportRawSlots(rawSlots, active)) {
        return false;
    }

    outSnapshot.majorVersion = ver.major;
    outSnapshot.minorVersion = ver.minor;
    outSnapshot.patchVersion = ver.patch;
    outSnapshot.gravityY = config_.gravityY;
    outSnapshot.streamPressure = config_.streamPressure;
    outSnapshot.airPressure = config_.airPressure;
    outSnapshot.capacity = pool_.capacity();
    outSnapshot.activeParticles = active;
    outSnapshot.totalFixedSteps = totalFixedSteps_;
    outSnapshot.totalExpiredParticles = totalExpiredParticles_;
    outSnapshot.totalQueryTruncations = totalQueryTruncations_;
    outSnapshot.totalThermalInteractions = totalThermalInteractions_;
    outSnapshot.totalCollisions = totalCollisions_;
    outSnapshot.totalTransitions = totalTransitions_;
    outSnapshot.totalDecays = totalDecays_;
    outSnapshot.totalStreamImpulses = totalStreamImpulses_;
    outSnapshot.totalAirPressureImpulses = totalAirPressureImpulses_;
    outSnapshot.totalPushedFallable = totalPushedFallable_;
    outSnapshot.totalElectricInteractions = totalElectricInteractions_;
    outSnapshot.totalLatentHeatDelta = totalLatentHeatDelta_;
    outSnapshot.slots = std::move(rawSlots);
    return true;
}

WorldError SimulationWorld::restoreSnapshot(const WorldSnapshot& snapshot) noexcept {
    if (!initialized_) {
        lastError_ = WorldError::NotInitialized;
        return lastError_;
    }

    const rm::core::EngineVersion ver = rm::core::getEngineVersion();
    if (snapshot.majorVersion != ver.major ||
        snapshot.minorVersion != ver.minor ||
        snapshot.capacity != pool_.capacity() ||
        snapshot.slots.size() != pool_.capacity()) {
        lastError_ = WorldError::SnapshotMismatch;
        return lastError_;
    }

    if (!pool_.importRawSlots(snapshot.slots)) {
        lastError_ = WorldError::PoolError;
        return lastError_;
    }

    if (std::isfinite(snapshot.gravityY)) {
        config_.gravityY = snapshot.gravityY;
    }
    if (isValidStreamConfig(snapshot.streamPressure)) {
        config_.streamPressure = snapshot.streamPressure;
    }
    if (isValidAirConfig(snapshot.airPressure)) {
        config_.airPressure = snapshot.airPressure;
    }

    totalFixedSteps_ = snapshot.totalFixedSteps;
    totalExpiredParticles_ = snapshot.totalExpiredParticles;
    totalQueryTruncations_ = snapshot.totalQueryTruncations;
    totalThermalInteractions_ = snapshot.totalThermalInteractions;
    totalCollisions_ = snapshot.totalCollisions;
    totalTransitions_ = snapshot.totalTransitions;
    totalDecays_ = snapshot.totalDecays;
    totalStreamImpulses_ = snapshot.totalStreamImpulses;
    totalAirPressureImpulses_ = snapshot.totalAirPressureImpulses;
    totalPushedFallable_ = snapshot.totalPushedFallable;
    totalElectricInteractions_ = snapshot.totalElectricInteractions;
    totalLatentHeatDelta_ = snapshot.totalLatentHeatDelta;
    lastStepQueryTruncations_ = 0;
    lastStepInteractions_ = 0;
    lastStepCollisions_ = 0;
    lastStepTransitions_ = 0;
    lastStepDecays_ = 0;
    lastStepStreamImpulses_ = 0;
    lastStepAirPressureImpulses_ = 0;
    lastStepPushedFallable_ = 0;
    lastStepElectricInteractions_ = 0;
    lastStepLatentHeatDelta_ = 0.0f;
    rebuildSpatialGrid();
    lastError_ = WorldError::None;
    return WorldError::None;
}

bool SimulationWorld::isInitialized() const noexcept { return initialized_; }
const WorldConfig& SimulationWorld::config() const noexcept { return config_; }
std::uint64_t SimulationWorld::totalFixedSteps() const noexcept { return totalFixedSteps_; }
std::uint64_t SimulationWorld::totalExpiredParticles() const noexcept { return totalExpiredParticles_; }
std::uint64_t SimulationWorld::totalQueryTruncations() const noexcept { return totalQueryTruncations_; }
std::uint64_t SimulationWorld::totalThermalInteractions() const noexcept { return totalThermalInteractions_; }
std::uint64_t SimulationWorld::totalCollisions() const noexcept { return totalCollisions_; }
std::uint64_t SimulationWorld::totalTransitions() const noexcept { return totalTransitions_; }
std::uint64_t SimulationWorld::totalDecays() const noexcept { return totalDecays_; }
std::uint64_t SimulationWorld::totalStreamImpulses() const noexcept { return totalStreamImpulses_; }
std::uint64_t SimulationWorld::totalAirPressureImpulses() const noexcept { return totalAirPressureImpulses_; }
std::uint64_t SimulationWorld::totalPushedFallable() const noexcept { return totalPushedFallable_; }
std::uint64_t SimulationWorld::totalElectricInteractions() const noexcept { return totalElectricInteractions_; }
double SimulationWorld::totalLatentHeatDelta() const noexcept { return totalLatentHeatDelta_; }
WorldError SimulationWorld::lastError() const noexcept { return lastError_; }
const rm::particles::ParticlePool& SimulationWorld::pool() const noexcept { return pool_; }
rm::particles::ParticlePool& SimulationWorld::poolMutable() noexcept { return pool_; }
const rm::grid::SpatialGrid& SimulationWorld::grid() const noexcept { return grid_; }

} // namespace rm::simulation
