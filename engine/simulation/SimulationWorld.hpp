#pragma once

#include "grid/SpatialGrid.hpp"
#include "materials/MaterialTable.hpp"
#include "particles/ParticlePool.hpp"
#include "simulation/StepRunner.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rm::simulation {

enum class WorldBoundsMode : std::uint8_t {
    ClampBounce = 0,
    DestroyOnExit = 1
};

enum class WorldError : std::uint8_t {
    None = 0,
    InvalidConfig,
    ArithmeticOverflow,
    PoolError,
    GridError,
    NotInitialized,
    SnapshotMismatch,
    HistoryEmpty
};

struct StreamPressureConfig {
    bool enabled{false};
    float centerX{0.0f};
    float centerY{0.0f};
    float radius{64.0f};
    float pressureX{0.0f};
    float pressureY{0.0f};
    bool falloffWithDistance{true};
};

struct AirPressureConfig {
    bool enabled{false};
    float ambientPressure{101.325f};
    float pressureX{0.0f};
    float pressureY{0.0f};
    float centerX{0.0f};
    float centerY{0.0f};
    float radius{64.0f};
    float radialPressure{0.0f};
    bool falloffWithDistance{true};
};

struct WorldConfig {
    float width{256.0f};
    float height{256.0f};
    float cellSize{4.0f};
    std::size_t maxCellCapacity{64};
    float gravityY{98.0f};
    float ambientTemperature{293.15f};
    float thermalExchangeRadius{8.0f};
    bool enableCollisions{true};
    bool enableTransitions{true};
    bool enableElectric{true};
    std::size_t maxParticles{4096};
    std::size_t payloadBudgetBytes{4096u * rm::particles::ParticlePool::bytesPerSlot()};
    std::size_t maxUndoHistory{32};
    WorldBoundsMode boundsMode{WorldBoundsMode::ClampBounce};
    StepConfig stepConfig{};
    StreamPressureConfig streamPressure{};
    AirPressureConfig airPressure{};
};

struct StepStats {
    std::uint32_t substepsExecuted{0};
    std::size_t activeParticles{0};
    std::size_t expiredThisFrame{0};
    std::size_t indexedParticlesLastStep{0};
    std::size_t droppedGridInsertsLastStep{0};
    std::size_t queryTruncationsLastStep{0};
    std::size_t thermalInteractionsLastStep{0};
    std::size_t collisionsLastStep{0};
    std::size_t transitionsLastStep{0};
    std::size_t decaysLastStep{0};
    std::size_t streamImpulsesLastStep{0};
    std::size_t airPressureImpulsesLastStep{0};
    std::size_t pushedFallableLastStep{0};
    std::size_t electricInteractionsLastStep{0};
    float latentHeatDeltaLastStep{0.0f};
    bool clampedFrameDelta{false};
    bool hitSubstepCap{false};
};

struct WorldSnapshot {
    std::uint32_t majorVersion{2};
    std::uint32_t minorVersion{0};
    std::uint32_t patchVersion{0};
    float gravityY{98.0f};
    StreamPressureConfig streamPressure{};
    AirPressureConfig airPressure{};
    std::size_t capacity{0};
    std::size_t activeParticles{0};
    std::uint64_t totalFixedSteps{0};
    std::uint64_t totalExpiredParticles{0};
    std::uint64_t totalQueryTruncations{0};
    std::uint64_t totalThermalInteractions{0};
    std::uint64_t totalCollisions{0};
    std::uint64_t totalTransitions{0};
    std::uint64_t totalDecays{0};
    std::uint64_t totalStreamImpulses{0};
    std::uint64_t totalAirPressureImpulses{0};
    std::uint64_t totalPushedFallable{0};
    std::uint64_t totalElectricInteractions{0};
    double totalLatentHeatDelta{0.0};
    std::vector<rm::particles::ParticleSlot> slots;
};

class SimulationWorld {
public:
    SimulationWorld() noexcept;

    WorldError initialize(const WorldConfig& config) noexcept;
    void clearParticles() noexcept;

    bool registerMaterial(rm::materials::MaterialId id, const rm::materials::MaterialDef& def) noexcept;
    const rm::materials::MaterialTable& materials() const noexcept;
    rm::materials::MaterialTable& materialsMutable() noexcept;

    rm::particles::SlotIndex spawnParticle(
        const rm::particles::ParticleSlot& initialState,
        rm::particles::PoolError* outPoolError = nullptr) noexcept;
    bool destroyParticle(rm::particles::SlotIndex index) noexcept;

    bool setGravityY(float gravityY) noexcept;
    float gravityY() const noexcept;

    bool setStreamPressure(const StreamPressureConfig& stream) noexcept;
    const StreamPressureConfig& streamPressure() const noexcept;
    std::size_t applyStreamImpulse(
        float centerX,
        float centerY,
        float radius,
        float impulseX,
        float impulseY,
        bool falloffWithDistance = true) noexcept;

    bool setAirPressure(const AirPressureConfig& air) noexcept;
    const AirPressureConfig& airPressure() const noexcept;
    float sampleAirPressureAt(float x, float y) const noexcept;

    bool saveUndoPoint();
    WorldError undo();
    WorldError redo();
    bool canUndo() const noexcept;
    bool canRedo() const noexcept;
    void clearHistory() noexcept;

    StepStats update(double frameDeltaSeconds) noexcept;
    void stepFixed(double fixedDt) noexcept;

    bool captureSnapshot(WorldSnapshot& outSnapshot) const;
    WorldError restoreSnapshot(const WorldSnapshot& snapshot) noexcept;

    bool isInitialized() const noexcept;
    const WorldConfig& config() const noexcept;
    std::uint64_t totalFixedSteps() const noexcept;
    std::uint64_t totalExpiredParticles() const noexcept;
    std::uint64_t totalQueryTruncations() const noexcept;
    std::uint64_t totalThermalInteractions() const noexcept;
    std::uint64_t totalCollisions() const noexcept;
    std::uint64_t totalTransitions() const noexcept;
    std::uint64_t totalDecays() const noexcept;
    std::uint64_t totalStreamImpulses() const noexcept;
    std::uint64_t totalAirPressureImpulses() const noexcept;
    std::uint64_t totalPushedFallable() const noexcept;
    std::uint64_t totalElectricInteractions() const noexcept;
    double totalLatentHeatDelta() const noexcept;
    WorldError lastError() const noexcept;

    const rm::particles::ParticlePool& pool() const noexcept;
    rm::particles::ParticlePool& poolMutable() noexcept;
    const rm::grid::SpatialGrid& grid() const noexcept;

private:
    static bool isValidWorldConfig(const WorldConfig& cfg) noexcept;
    static bool isValidStreamConfig(const StreamPressureConfig& stream) noexcept;
    static bool isValidAirConfig(const AirPressureConfig& air) noexcept;
    bool isImmovableWall(const rm::materials::MaterialDef& mat) const noexcept;
    void rebuildSpatialGrid() noexcept;
    void applyStreamPressureField(float dt, std::size_t& impulseCount, std::size_t& pushedFallable) noexcept;
    void applyAirPressureField(float dt, std::size_t& impulseCount, std::size_t& pushedFallable) noexcept;
    void applyElectricInteractions(float dt, std::size_t& interactionCount, std::size_t& truncations) noexcept;
    void applyThermalInteractions(float dt, std::size_t& interactionCount, std::size_t& truncations) noexcept;
    void applyPairwiseCollisions(std::size_t& collisionCount, std::size_t& truncations) noexcept;
    void applyMaterialTransitions(
        float dt,
        std::size_t& transitionCount,
        std::size_t& decayCount,
        float& latentHeatDelta) noexcept;
    void applySingleFixedStep(float dt, std::size_t& expiredCount) noexcept;

    WorldConfig config_{};
    rm::materials::MaterialTable materials_;
    rm::particles::ParticlePool pool_;
    rm::grid::SpatialGrid grid_;
    StepRunner runner_;
    std::vector<WorldSnapshot> undoStack_;
    std::vector<WorldSnapshot> redoStack_;
    std::uint64_t rngState_{0x9E3779B97F4A7C15ULL};
    std::uint64_t totalFixedSteps_{0};
    std::uint64_t totalExpiredParticles_{0};
    std::uint64_t totalQueryTruncations_{0};
    std::uint64_t totalThermalInteractions_{0};
    std::uint64_t totalCollisions_{0};
    std::uint64_t totalTransitions_{0};
    std::uint64_t totalDecays_{0};
    std::uint64_t totalStreamImpulses_{0};
    std::uint64_t totalAirPressureImpulses_{0};
    std::uint64_t totalPushedFallable_{0};
    std::uint64_t totalElectricInteractions_{0};
    double totalLatentHeatDelta_{0.0};
    std::size_t lastStepQueryTruncations_{0};
    std::size_t lastStepInteractions_{0};
    std::size_t lastStepCollisions_{0};
    std::size_t lastStepTransitions_{0};
    std::size_t lastStepDecays_{0};
    std::size_t lastStepStreamImpulses_{0};
    std::size_t lastStepAirPressureImpulses_{0};
    std::size_t lastStepPushedFallable_{0};
    std::size_t lastStepElectricInteractions_{0};
    float lastStepLatentHeatDelta_{0.0f};
    WorldError lastError_{WorldError::None};
    bool initialized_{false};
};

} // namespace rm::simulation
