#include "simulation/SimulationWorld.hpp"
#include <cmath>
#include <cstdio>

#define RM_EXPECT(cond) do { \
    if (!(cond)) { \
        std::printf("[FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        ++failures; \
    } \
} while (0)

int runSimulationWorldTests() {
    int failures = 0;
    using namespace rm::simulation;
    using namespace rm::particles;
    using namespace rm::materials;

    WorldConfig cfg{};
    cfg.width = 100.0f;
    cfg.height = 100.0f;
    cfg.cellSize = 20.0f;
    cfg.maxCellCapacity = 32;
    cfg.gravityY = 0.0f;
    cfg.ambientTemperature = 300.0f;
    cfg.thermalExchangeRadius = 10.0f;
    cfg.enableCollisions = true;
    cfg.enableTransitions = true;
    cfg.maxParticles = 64;
    cfg.payloadBudgetBytes = 64u * ParticlePool::bytesPerSlot();
    cfg.stepConfig = StepConfig{0.1, 0.5, 4};

    SimulationWorld world;
    RM_EXPECT(world.initialize(cfg) == WorldError::None);

    MaterialDef solidMat{};
    solidMat.phase = MaterialPhase::Solid;
    solidMat.collisionRadius = 3.0f;
    solidMat.restitution = 0.8f;
    solidMat.meltTemperature = 350.0f;
    solidMat.latentHeatMelt = 20.0f;
    solidMat.meltToMaterial = 2;
    solidMat.flags = MAT_FLAG_MELTABLE;
    RM_EXPECT(world.registerMaterial(1, solidMat));

    MaterialDef liquidMat{};
    liquidMat.phase = MaterialPhase::Liquid;
    liquidMat.collisionRadius = 3.0f;
    liquidMat.restitution = 0.8f;
    RM_EXPECT(world.registerMaterial(2, liquidMat));

    ParticleSlot pA{};
    pA.x = 40.0f;
    pA.y = 40.0f;
    pA.vx = 10.0f;
    pA.vy = 0.0f;
    pA.mass = 2.0f;
    pA.temperature = 360.0f;
    pA.material = 1;

    ParticleSlot pB{};
    pB.x = 43.0f;
    pB.y = 40.0f;
    pB.vx = -10.0f;
    pB.vy = 0.0f;
    pB.mass = 2.0f;
    pB.temperature = 300.0f;
    pB.material = 2;

    SlotIndex idA = world.spawnParticle(pA);
    SlotIndex idB = world.spawnParticle(pB);
    RM_EXPECT(idA != INVALID_SLOT && idB != INVALID_SLOT);

    StepStats st = world.update(0.1);
    RM_EXPECT(st.substepsExecuted == 1);
    RM_EXPECT(st.collisionsLastStep >= 1);
    RM_EXPECT(st.transitionsLastStep == 1);
    RM_EXPECT(st.queryTruncationsLastStep == 0);
    RM_EXPECT(std::fabs(st.latentHeatDeltaLastStep - (-20.0f)) < 1e-4f);
    RM_EXPECT(std::fabs(world.totalLatentHeatDelta() - (-20.0)) < 1e-4);

    WorldSnapshot snap{};
    RM_EXPECT(world.captureSnapshot(snap));
    RM_EXPECT(snap.activeParticles == 2);
    RM_EXPECT(snap.totalFixedSteps == 1);

    world.clearParticles();
    RM_EXPECT(world.pool().activeCount() == 0);
    RM_EXPECT(world.restoreSnapshot(snap) == WorldError::None);
    RM_EXPECT(world.pool().activeCount() == 2);
    RM_EXPECT(world.totalFixedSteps() == 1);

    return failures;
}
