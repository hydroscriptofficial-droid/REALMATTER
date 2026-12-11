#pragma once

#include "particles/ParticlePool.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rm::grid {

enum class GridError : std::uint8_t {
    None = 0,
    InvalidConfig,
    ArithmeticOverflow,
    CellFull,
    OutOfBounds,
    NotConfigured,
    OutOfMemory
};

enum class InsertStatus : std::uint8_t {
    Inserted = 0,
    ClampedToEdge,
    CellFull,
    InvalidSlot,
    NotConfigured
};

class SpatialGrid {
public:
    SpatialGrid() noexcept = default;

    GridError configure(
        float worldWidth,
        float worldHeight,
        float cellSize,
        std::size_t maxEntriesPerCell) noexcept;

    void clear() noexcept;

    InsertStatus insert(float x, float y, rm::particles::SlotIndex slot) noexcept;

    std::size_t cellIndexForPosition(float x, float y, bool& clamped) const noexcept;
    std::size_t cellCountInCell(std::size_t cellIndex) const noexcept;

    std::size_t queryCell(
        std::size_t cellIndex,
        rm::particles::SlotIndex* outSlots,
        std::size_t maxOut) const noexcept;

    std::size_t queryRadius(
        float centerX,
        float centerY,
        float radius,
        rm::particles::SlotIndex* outSlots,
        std::size_t maxOut) const noexcept;

    bool isConfigured() const noexcept;
    float worldWidth() const noexcept;
    float worldHeight() const noexcept;
    float cellSize() const noexcept;
    std::size_t cols() const noexcept;
    std::size_t rows() const noexcept;
    std::size_t cellCount() const noexcept;
    std::size_t maxEntriesPerCell() const noexcept;
    std::size_t totalInsertedThisStep() const noexcept;
    std::size_t droppedInsertsThisStep() const noexcept;
    bool wasLastQueryTruncated() const noexcept;
    GridError lastError() const noexcept;

private:
    float width_{0.0f};
    float height_{0.0f};
    float cellSize_{0.0f};
    std::size_t cols_{0};
    std::size_t rows_{0};
    std::size_t maxEntriesPerCell_{0};
    std::size_t totalInserted_{0};
    std::size_t droppedInserts_{0};
    mutable bool lastQueryTruncated_{false};
    GridError lastError_{GridError::None};
    bool configured_{false};

    std::vector<std::size_t> cellCounts_;
    std::vector<rm::particles::SlotIndex> entries_;
};

} // namespace rm::grid
