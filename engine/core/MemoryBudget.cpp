#include "core/MemoryBudget.hpp"
#include <limits>

namespace rm::core {

MemoryBudget::MemoryBudget(std::size_t maxPayloadBytes) noexcept
    : maxBytes_(maxPayloadBytes), allocatedBytes_(0) {}

std::size_t MemoryBudget::maxBytes() const noexcept {
    return maxBytes_;
}

std::size_t MemoryBudget::allocatedBytes() const noexcept {
    return allocatedBytes_;
}

std::size_t MemoryBudget::remainingBytes() const noexcept {
    return (maxBytes_ >= allocatedBytes_) ? (maxBytes_ - allocatedBytes_) : 0;
}

AllocationCheck MemoryBudget::calculateBytes(std::size_t count, std::size_t bytesPerElement) noexcept {
    if (count == 0 || bytesPerElement == 0) {
        return AllocationCheck{true, 0, false};
    }
    const std::size_t maxSize = std::numeric_limits<std::size_t>::max();
    if (count > maxSize / bytesPerElement) {
        return AllocationCheck{false, 0, true};
    }
    return AllocationCheck{true, count * bytesPerElement, false};
}

AllocationCheck MemoryBudget::canAllocate(std::size_t count, std::size_t bytesPerElement) const noexcept {
    AllocationCheck check = calculateBytes(count, bytesPerElement);
    if (!check.ok) {
        return check;
    }
    if (check.requiredBytes > remainingBytes()) {
        check.ok = false;
    }
    return check;
}

bool MemoryBudget::tryCommit(std::size_t bytes) noexcept {
    if (bytes > remainingBytes()) {
        return false;
    }
    allocatedBytes_ += bytes;
    return true;
}

void MemoryBudget::release(std::size_t bytes) noexcept {
    if (bytes >= allocatedBytes_) {
        allocatedBytes_ = 0;
    } else {
        allocatedBytes_ -= bytes;
    }
}

void MemoryBudget::reset() noexcept {
    allocatedBytes_ = 0;
}

} // namespace rm::core
