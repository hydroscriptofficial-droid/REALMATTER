#include "core/MemoryBudget.hpp"
#include <cstdio>
#include <limits>

#define RM_EXPECT(cond) do { \
    if (!(cond)) { \
        std::printf("[FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        ++failures; \
    } \
} while (0)

int runMemoryBudgetTests() {
    int failures = 0;
    using rm::core::MemoryBudget;
    using rm::core::AllocationCheck;

    const std::size_t maxSz = std::numeric_limits<std::size_t>::max();
    AllocationCheck ovf = MemoryBudget::calculateBytes(maxSz, 2);
    RM_EXPECT(!ovf.ok);
    RM_EXPECT(ovf.overflow);

    MemoryBudget budget(400);
    AllocationCheck exact = budget.canAllocate(10, 40);
    RM_EXPECT(exact.ok);
    RM_EXPECT(!exact.overflow);
    RM_EXPECT(exact.requiredBytes == 400);
    RM_EXPECT(budget.tryCommit(400));
    RM_EXPECT(budget.remainingBytes() == 0);

    RM_EXPECT(!budget.tryCommit(1));
    budget.release(150);
    RM_EXPECT(budget.remainingBytes() == 150);

    return failures;
}
