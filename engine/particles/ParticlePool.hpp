#pragma once

#include "core/MemoryBudget.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rm::particles {

using MaterialId = std::uint16_t;
using ParticleFlags = std::uint16_t;
using SlotIndex = std::uint32_t;

constexpr SlotIndex INVALID_SLOT = 0xFFFFFFFFu;

struct ParticleSlot {
    float x{0.0f};
    float y{0.0f};
    float vx{0.0f};
    float vy{0.0f};
    float mass{1.0f};
    float temperature{293.15f};
    float life{0.0f};
    float maxLife{0.0f};
    MaterialId material{0};
    ParticleFlags flags{0};
    std::uint8_t active{0};
    std::uint8_t padding[3]{0, 0, 0};
};

enum class PoolError : std::uint8_t {
    None = 0,
    BudgetExceeded,
    ArithmeticOverflow,
    CapacityExceeded,
    InvalidSlot,
    OutOfMemory
};

class ParticlePool {
public:
    explicit ParticlePool(std::size_t payloadBudgetBytes) noexcept;

    static constexpr std::size_t bytesPerSlot() noexcept {
        return sizeof(ParticleSlot);
    }

    PoolError reserve(std::size_t slotCount) noexcept;
    void clear() noexcept;

    SlotIndex spawn(const ParticleSlot& initialState, PoolError* outError = nullptr) noexcept;
    bool destroy(SlotIndex index) noexcept;

    ParticleSlot* getMutable(SlotIndex index) noexcept;
    const ParticleSlot* get(SlotIndex index) const noexcept;

    bool exportRawSlots(std::vector<ParticleSlot>& outSlots, std::size_t& outActiveCount) const;
    bool importRawSlots(const std::vector<ParticleSlot>& rawSlots) noexcept;

    std::size_t capacity() const noexcept;
    std::size_t activeCount() const noexcept;
    std::size_t payloadBytesUsed() const noexcept;
    std::size_t payloadBudgetBytes() const noexcept;
    PoolError lastError() const noexcept;

private:
    rm::core::MemoryBudget budget_;
    std::vector<ParticleSlot> slots_;
    std::vector<SlotIndex> freeList_;
    std::size_t activeCount_{0};
    PoolError lastError_{PoolError::None};
};

} // namespace rm::particles
