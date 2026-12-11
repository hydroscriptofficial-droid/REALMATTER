#include "grid/SpatialGrid.hpp"
#include "core/MemoryBudget.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <new>

namespace rm::grid {

GridError SpatialGrid::configure(
    float worldWidth,
    float worldHeight,
    float cellSize,
    std::size_t maxEntriesPerCell) noexcept {
    if (!std::isfinite(worldWidth) || worldWidth <= 0.0f ||
        !std::isfinite(worldHeight) || worldHeight <= 0.0f ||
        !std::isfinite(cellSize) || cellSize <= 0.0f ||
        maxEntriesPerCell == 0) {
        lastError_ = GridError::InvalidConfig;
        return lastError_;
    }

    const float rawCols = std::ceil(worldWidth / cellSize);
    const float rawRows = std::ceil(worldHeight / cellSize);
    if (!std::isfinite(rawCols) || !std::isfinite(rawRows) || rawCols <= 0.0f || rawRows <= 0.0f) {
        lastError_ = GridError::InvalidConfig;
        return lastError_;
    }

    const auto maxDim = static_cast<long double>(std::numeric_limits<std::size_t>::max() / 2u);
    if (static_cast<long double>(rawCols) > maxDim || static_cast<long double>(rawRows) > maxDim) {
        lastError_ = GridError::ArithmeticOverflow;
        return lastError_;
    }

    const std::size_t c = static_cast<std::size_t>(rawCols);
    const std::size_t r = static_cast<std::size_t>(rawRows);

    const rm::core::AllocationCheck cellCheck =
        rm::core::MemoryBudget::calculateBytes(c, r);
    if (!cellCheck.ok || cellCheck.overflow || cellCheck.requiredBytes == 0) {
        lastError_ = GridError::ArithmeticOverflow;
        return lastError_;
    }

    const std::size_t totalCells = cellCheck.requiredBytes;
    const rm::core::AllocationCheck entryCheck =
        rm::core::MemoryBudget::calculateBytes(totalCells, maxEntriesPerCell);
    if (!entryCheck.ok || entryCheck.overflow || entryCheck.requiredBytes == 0) {
        lastError_ = GridError::ArithmeticOverflow;
        return lastError_;
    }

    try {
        std::vector<std::size_t> nextCounts(totalCells, 0);
        std::vector<rm::particles::SlotIndex> nextEntries(
            entryCheck.requiredBytes, rm::particles::INVALID_SLOT);

        width_ = worldWidth;
        height_ = worldHeight;
        cellSize_ = cellSize;
        cols_ = c;
        rows_ = r;
        maxEntriesPerCell_ = maxEntriesPerCell;
        totalInserted_ = 0;
        droppedInserts_ = 0;
        lastQueryTruncated_ = false;
        cellCounts_ = std::move(nextCounts);
        entries_ = std::move(nextEntries);
        configured_ = true;
        lastError_ = GridError::None;
        return GridError::None;
    } catch (const std::bad_alloc&) {
        lastError_ = GridError::OutOfMemory;
        return lastError_;
    }
}

void SpatialGrid::clear() noexcept {
    if (!configured_) {
        return;
    }
    std::fill(cellCounts_.begin(), cellCounts_.end(), 0);
    totalInserted_ = 0;
    droppedInserts_ = 0;
    lastQueryTruncated_ = false;
    lastError_ = GridError::None;
}

std::size_t SpatialGrid::cellIndexForPosition(float x, float y, bool& clamped) const noexcept {
    clamped = false;
    if (!configured_ || cols_ == 0 || rows_ == 0) {
        return 0;
    }

    float safeX = 0.0f;
    if (!std::isfinite(x)) {
        safeX = 0.0f;
        clamped = true;
    } else {
        safeX = x;
    }

    float safeY = 0.0f;
    if (!std::isfinite(y)) {
        safeY = 0.0f;
        clamped = true;
    } else {
        safeY = y;
    }

    if (safeX < 0.0f) {
        safeX = 0.0f;
        clamped = true;
    } else if (safeX >= width_) {
        safeX = std::nextafter(width_, 0.0f);
        if (safeX < 0.0f) {
            safeX = 0.0f;
        }
        clamped = true;
    }

    if (safeY < 0.0f) {
        safeY = 0.0f;
        clamped = true;
    } else if (safeY >= height_) {
        safeY = std::nextafter(height_, 0.0f);
        if (safeY < 0.0f) {
            safeY = 0.0f;
        }
        clamped = true;
    }

    const float colFloat = std::floor(safeX / cellSize_);
    const float rowFloat = std::floor(safeY / cellSize_);

    std::size_t col = (colFloat > 0.0f) ? static_cast<std::size_t>(colFloat) : 0;
    std::size_t row = (rowFloat > 0.0f) ? static_cast<std::size_t>(rowFloat) : 0;

    if (col >= cols_) {
        col = cols_ - 1;
        clamped = true;
    }
    if (row >= rows_) {
        row = rows_ - 1;
        clamped = true;
    }

    return row * cols_ + col;
}

InsertStatus SpatialGrid::insert(float x, float y, rm::particles::SlotIndex slot) noexcept {
    if (!configured_) {
        lastError_ = GridError::NotConfigured;
        return InsertStatus::NotConfigured;
    }
    if (slot == rm::particles::INVALID_SLOT) {
        return InsertStatus::InvalidSlot;
    }

    bool clamped = false;
    const std::size_t cIdx = cellIndexForPosition(x, y, clamped);
    const std::size_t count = cellCounts_[cIdx];
    if (count >= maxEntriesPerCell_) {
        ++droppedInserts_;
        lastError_ = GridError::CellFull;
        return InsertStatus::CellFull;
    }

    entries_[cIdx * maxEntriesPerCell_ + count] = slot;
    cellCounts_[cIdx] = count + 1;
    ++totalInserted_;
    return clamped ? InsertStatus::ClampedToEdge : InsertStatus::Inserted;
}

std::size_t SpatialGrid::cellCountInCell(std::size_t cellIndex) const noexcept {
    if (!configured_ || cellIndex >= cellCounts_.size()) {
        return 0;
    }
    return cellCounts_[cellIndex];
}

std::size_t SpatialGrid::queryCell(
    std::size_t cellIndex,
    rm::particles::SlotIndex* outSlots,
    std::size_t maxOut) const noexcept {
    if (!configured_ || outSlots == nullptr || maxOut == 0 || cellIndex >= cellCounts_.size()) {
        return 0;
    }

    const std::size_t count = std::min(cellCounts_[cellIndex], maxOut);
    const std::size_t base = cellIndex * maxEntriesPerCell_;
    for (std::size_t i = 0; i < count; ++i) {
        outSlots[i] = entries_[base + i];
    }
    return count;
}

std::size_t SpatialGrid::queryRadius(
    float centerX,
    float centerY,
    float radius,
    rm::particles::SlotIndex* outSlots,
    std::size_t maxOut) const noexcept {
    lastQueryTruncated_ = false;
    if (!configured_ || outSlots == nullptr || maxOut == 0 ||
        !std::isfinite(centerX) || !std::isfinite(centerY) ||
        !std::isfinite(radius) || radius < 0.0f) {
        return 0;
    }

    bool dummyClamp = false;
    (void)cellIndexForPosition(centerX, centerY, dummyClamp);

    const float minX = std::max(0.0f, centerX - radius);
    const float maxX = std::min(std::nextafter(width_, 0.0f), centerX + radius);
    const float minY = std::max(0.0f, centerY - radius);
    const float maxY = std::min(std::nextafter(height_, 0.0f), centerY + radius);

    if (minX > maxX || minY > maxY) {
        return 0;
    }

    const std::size_t cMin = static_cast<std::size_t>(std::max(0.0f, std::floor(minX / cellSize_)));
    const std::size_t cMax = std::min(cols_ - 1, static_cast<std::size_t>(std::max(0.0f, std::floor(maxX / cellSize_))));
    const std::size_t rMin = static_cast<std::size_t>(std::max(0.0f, std::floor(minY / cellSize_)));
    const std::size_t rMax = std::min(rows_ - 1, static_cast<std::size_t>(std::max(0.0f, std::floor(maxY / cellSize_))));

    std::size_t written = 0;
    for (std::size_t r = rMin; r <= rMax; ++r) {
        for (std::size_t c = cMin; c <= cMax; ++c) {
            const std::size_t cIdx = r * cols_ + c;
            const std::size_t cnt = cellCounts_[cIdx];
            const std::size_t base = cIdx * maxEntriesPerCell_;
            for (std::size_t i = 0; i < cnt; ++i) {
                if (written >= maxOut) {
                    lastQueryTruncated_ = true;
                    return written;
                }
                outSlots[written++] = entries_[base + i];
            }
        }
    }
    return written;
}

bool SpatialGrid::isConfigured() const noexcept { return configured_; }
float SpatialGrid::worldWidth() const noexcept { return width_; }
float SpatialGrid::worldHeight() const noexcept { return height_; }
float SpatialGrid::cellSize() const noexcept { return cellSize_; }
std::size_t SpatialGrid::cols() const noexcept { return cols_; }
std::size_t SpatialGrid::rows() const noexcept { return rows_; }
std::size_t SpatialGrid::cellCount() const noexcept { return cellCounts_.size(); }
std::size_t SpatialGrid::maxEntriesPerCell() const noexcept { return maxEntriesPerCell_; }
std::size_t SpatialGrid::totalInsertedThisStep() const noexcept { return totalInserted_; }
std::size_t SpatialGrid::droppedInsertsThisStep() const noexcept { return droppedInserts_; }
bool SpatialGrid::wasLastQueryTruncated() const noexcept { return lastQueryTruncated_; }
GridError SpatialGrid::lastError() const noexcept { return lastError_; }

} // namespace rm::grid
