#include "materials/ElementLoader.hpp"
#include "simulation/SimulationWorld.hpp"
#include <cmath>
#include <cstdio>

#define RM_EXPECT(cond) do { \
    if (!(cond)) { \
        std::printf("[FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        ++failures; \
    } \
} while (0)

int runElementLoaderTests() {
    int failures = 0;
    using namespace rm::materials;
    using namespace rm::simulation;
    using namespace rm::particles;

    WorldConfig cfg{};
    cfg.width = 128.0f;
    cfg.height = 128.0f;
    cfg.cellSize = 16.0f;
    cfg.maxCellCapacity = 32;
    cfg.gravityY = 10.0f;
    cfg.maxParticles = 32;
    cfg.payloadBudgetBytes = 32u * ParticlePool::bytesPerSlot();
    cfg.stepConfig = StepConfig{0.1, 0.5, 4};

    SimulationWorld world;
    RM_EXPECT(world.initialize(cfg) == WorldError::None);

    ElementSpec spec{};
    spec.id = 7;
    spec.x = 25.0f;
    spec.y = 30.0f;
    spec.vx = 4.0f;
    spec.vy = 0.0f;
    spec.mass = 1.5f;
    spec.temperature = 310.0f;
    spec.material.gravityScale = 1.0f;
    spec.material.collisionRadius = 2.0f;
    spec.material.phase = MaterialPhase::Solid;
    spec.material.flags = MAT_FLAG_AMBIENT_COOLING;

    InstantLoadResult res = loadElementImmediately(world, spec);
    RM_EXPECT(res.ok);
    RM_EXPECT(res.materialReady);
    RM_EXPECT(res.slot != INVALID_SLOT);
    RM_EXPECT(world.pool().activeCount() == 1);

    world.stepFixed(0.1);
    const ParticleSlot* p = world.pool().get(res.slot);
    RM_EXPECT(p != nullptr);
    if (p != nullptr) {
        RM_EXPECT(p->active == 1);
        RM_EXPECT(p->material == 7);
        RM_EXPECT(std::fabs(p->x - 25.4f) < 1e-4f);
        RM_EXPECT(std::fabs(p->vy - 1.0f) < 1e-4f);
    }

    return failures;
}
