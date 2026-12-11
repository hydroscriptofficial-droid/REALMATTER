#pragma once

#include <cstddef>
#include <cstdint>

namespace rm::core {

struct AllocationCheck {
    bool ok{false};
    std::size_t requiredBytes{0};
    bool overflow{false};
};

class MemoryBudget {
public:
    explicit MemoryBudget(std::size_t maxPayloadBytes = 0) noexcept;

    std::size_t maxBytes() const noexcept;
    std::size_t allocatedBytes() const noexcept;
    std::size_t remainingBytes() const noexcept;

    static AllocationCheck calculateBytes(std::size_t count, std::size_t bytesPerElement) noexcept;
    AllocationCheck canAllocate(std::size_t count, std::size_t bytesPerElement) const noexcept;

    bool tryCommit(std::size_t bytes) noexcept;
    void release(std::size_t bytes) noexcept;
    void reset() noexcept;

private:
    std::size_t maxBytes_{0};
    std::size_t allocatedBytes_{0};
};

} // namespace rm::core
