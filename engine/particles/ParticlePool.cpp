#include "particles/ParticlePool.hpp"
#include <limits>
#include <new>

namespace rm::particles {

ParticlePool::ParticlePool(std::size_t payloadBudgetBytes) noexcept
    : budget_(payloadBudgetBytes) {}

PoolError ParticlePool::reserve(std::size_t slotCount) noexcept {
    const rm::core::AllocationCheck check =
        rm::core::MemoryBudget::calculateBytes(slotCount, bytesPerSlot());

    if (check.overflow) {
        lastError_ = PoolError::ArithmeticOverflow;
        return lastError_;
    }

    if (slotCount > static_cast<std::size_t>(std::numeric_limits<SlotIndex>::max() - 1u)) {
        lastError_ = PoolError::CapacityExceeded;
        return lastError_;
    }

    if (check.requiredBytes > budget_.maxBytes()) {
        lastError_ = PoolError::BudgetExceeded;
        return lastError_;
    }

    try {
        std::vector<ParticleSlot> newSlots(slotCount);
        std::vector<SlotIndex> newFreeList;
        newFreeList.reserve(slotCount);

        for (std::size_t i = slotCount; i > 0; --i) {
            newFreeList.push_back(static_cast<SlotIndex>(i - 1));
        }

        slots_ = std::move(newSlots);
        freeList_ = std::move(newFreeList);
        activeCount_ = 0;
        budget_.reset();
        (void)budget_.tryCommit(check.requiredBytes);
        lastError_ = PoolError::None;
        return lastError_;
    } catch (const std::bad_alloc&) {
        lastError_ = PoolError::OutOfMemory;
        return lastError_;
    }
}

void ParticlePool::clear() noexcept {
    freeList_.clear();
    for (std::size_t i = slots_.size(); i > 0; --i) {
        const std::size_t idx = i - 1;
        slots_[idx] = ParticleSlot{};
        freeList_.push_back(static_cast<SlotIndex>(idx));
    }
    activeCount_ = 0;
    lastError_ = PoolError::None;
}

SlotIndex ParticlePool::spawn(const ParticleSlot& initialState, PoolError* outError) noexcept {
    if (freeList_.empty()) {
        lastError_ = PoolError::CapacityExceeded;
        if (outError != nullptr) {
            *outError = lastError_;
        }
        return INVALID_SLOT;
    }

    const SlotIndex idx = freeList_.back();
    freeList_.pop_back();

    slots_[idx] = initialState;
    slots_[idx].active = 1;
    ++activeCount_;

    lastError_ = PoolError::None;
    if (outError != nullptr) {
        *outError = PoolError::None;
    }
    return idx;
}

bool ParticlePool::destroy(SlotIndex index) noexcept {
    if (index >= slots_.size() || slots_[index].active == 0) {
        lastError_ = PoolError::InvalidSlot;
        return false;
    }

    slots_[index] = ParticleSlot{};
    freeList_.push_back(index);
    --activeCount_;
    lastError_ = PoolError::None;
    return true;
}

ParticleSlot* ParticlePool::getMutable(SlotIndex index) noexcept {
    if (index >= slots_.size() || slots_[index].active == 0) {
        return nullptr;
    }
    return &slots_[index];
}

const ParticleSlot* ParticlePool::get(SlotIndex index) const noexcept {
    if (index >= slots_.size() || slots_[index].active == 0) {
        return nullptr;
    }
    return &slots_[index];
}

bool ParticlePool::exportRawSlots(std::vector<ParticleSlot>& outSlots, std::size_t& outActiveCount) const {
    try {
        outSlots = slots_;
        outActiveCount = activeCount_;
        return true;
    } catch (const std::bad_alloc&) {
        return false;
    }
}

bool ParticlePool::importRawSlots(const std::vector<ParticleSlot>& rawSlots) noexcept {
    if (rawSlots.size() != slots_.size()) {
        lastError_ = PoolError::CapacityExceeded;
        return false;
    }

    std::vector<SlotIndex> rebuiltFreeList;
    try {
        rebuiltFreeList.reserve(rawSlots.size());
    } catch (const std::bad_alloc&) {
        lastError_ = PoolError::OutOfMemory;
        return false;
    }

    std::size_t rebuiltActive = 0;
    for (std::size_t i = rawSlots.size(); i > 0; --i) {
        const std::size_t idx = i - 1;
        if (rawSlots[idx].active != 0) {
            ++rebuiltActive;
        } else {
            rebuiltFreeList.push_back(static_cast<SlotIndex>(idx));
        }
    }

    slots_ = rawSlots;
    freeList_ = std::move(rebuiltFreeList);
    activeCount_ = rebuiltActive;
    lastError_ = PoolError::None;
    return true;
}

std::size_t ParticlePool::capacity() const noexcept {
    return slots_.size();
}

std::size_t ParticlePool::activeCount() const noexcept {
    return activeCount_;
}

std::size_t ParticlePool::payloadBytesUsed() const noexcept {
    return budget_.allocatedBytes();
}

std::size_t ParticlePool::payloadBudgetBytes() const noexcept {
    return budget_.maxBytes();
}

PoolError ParticlePool::lastError() const noexcept {
    return lastError_;
}

} // namespace rm::particles
