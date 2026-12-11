#include "particles/ParticlePool.hpp"
#include "core/Version.hpp"
#include <cstdio>
#include <cstring>
#include <limits>

#define RM_EXPECT(cond) do { \
    if (!(cond)) { \
        std::printf("[FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        ++failures; \
    } \
} while (0)

int runParticlePoolTests() {
    int failures = 0;
    using namespace rm::particles;

    RM_EXPECT(std::strcmp(rm::core::getEngineVersionString(), "2.0.0") == 0);

    const std::size_t slotSize = ParticlePool::bytesPerSlot();
    RM_EXPECT(slotSize > 0);

    constexpr std::size_t kSlots = 4096;
    ParticlePool pool(kSlots * slotSize);
    RM_EXPECT(pool.reserve(kSlots) == PoolError::None);
    RM_EXPECT(pool.capacity() == kSlots);
    RM_EXPECT(pool.payloadBytesUsed() == kSlots * slotSize);

    RM_EXPECT(pool.reserve(kSlots + 1) == PoolError::BudgetExceeded);
    RM_EXPECT(pool.capacity() == kSlots);

    RM_EXPECT(pool.reserve(std::numeric_limits<std::size_t>::max()) == PoolError::ArithmeticOverflow);
    RM_EXPECT(pool.capacity() == kSlots);

    ParticleSlot init{};
    init.x = 12.5f;
    init.y = -4.0f;
    init.material = 3;

    PoolError err = PoolError::None;
    SlotIndex idx0 = pool.spawn(init, &err);
    RM_EXPECT(err == PoolError::None);
    RM_EXPECT(idx0 == 0);
    RM_EXPECT(pool.activeCount() == 1);

    ParticleSlot* p0 = pool.getMutable(idx0);
    RM_EXPECT(p0 != nullptr);
    if (p0 != nullptr) {
        RM_EXPECT(p0->x == 12.5f);
        p0->vx = 2.0f;
    }

    RM_EXPECT(pool.destroy(idx0));
    RM_EXPECT(pool.activeCount() == 0);
    RM_EXPECT(pool.get(idx0) == nullptr);
    RM_EXPECT(!pool.destroy(idx0));

    SlotIndex idxReused = pool.spawn(init, &err);
    RM_EXPECT(idxReused == 0);
    RM_EXPECT(pool.activeCount() == 1);

    pool.clear();
    RM_EXPECT(pool.activeCount() == 0);

    return failures;
}
