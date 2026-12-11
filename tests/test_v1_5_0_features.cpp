#include "simulation/SimulationWorld.hpp"
#include "materials/ElementLoader.hpp"
#include <cmath>
#include <cstdio>

#define RM_EXPECT(cond) do { \
    if (!(cond)) { \
        std::printf("[FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        ++failures; \
    } \
} while (0)

int runV150FeatureTests() {
    int failures = 0;
    using namespace rm::simulation;
    using namespace rm::materials;
    using namespace rm::particles;

    WorldConfig cfg{};
    cfg.width = 200.0f;
    cfg.height = 200.0f;
    cfg.cellSize = 20.0f;
    cfg.maxCellCapacity = 64;
    cfg.gravityY = 50.0f;
    cfg.enableCollisions = false;
    cfg.enableTransitions = true;
    cfg.maxParticles = 128;
    cfg.payloadBudgetBytes = 128u * ParticlePool::bytesPerSlot();
    cfg.stepConfig = StepConfig{0.1, 0.5, 4};

    SimulationWorld world;
    RM_EXPECT(world.initialize(cfg) == WorldError::None);

    MaterialDef solidDef{};
    solidDef.phase = MaterialPhase::Solid;
    solidDef.gravityScale = 1.0f;
    RM_EXPECT(world.registerMaterial(1, solidDef));

    MaterialDef liqDef{};
    liqDef.phase = MaterialPhase::Liquid;
    liqDef.gravityScale = 1.0f;
    liqDef.spreadForce = 10.0f;
    RM_EXPECT(world.registerMaterial(2, liqDef));

    MaterialDef gasDef{};
    gasDef.phase = MaterialPhase::Gas;
    gasDef.gravityScale = -0.5f;
    gasDef.spreadForce = 15.0f;
    RM_EXPECT(world.registerMaterial(3, gasDef));

    MaterialDef stableDaughter{};
    stableDaughter.phase = MaterialPhase::Solid;
    stableDaughter.gravityScale = 1.0f;
    RM_EXPECT(world.registerMaterial(5, stableDaughter));

    MaterialDef radDef{};
    radDef.phase = MaterialPhase::Radioactive;
    radDef.gravityScale = 1.0f;
    radDef.decayRate = 1.0f;
    radDef.decayHeatRelease = 25.0f;
    radDef.decayToMaterial = 5;
    radDef.flags = MAT_FLAG_RADIOACTIVE;
    RM_EXPECT(world.registerMaterial(4, radDef));

    ElementSpec gasSpec{};
    gasSpec.id = 3;
    gasSpec.x = 100.0f;
    gasSpec.y = 100.0f;
    gasSpec.registerMaterialFirst = false;
    InstantLoadResult gasRes = loadElementImmediately(world, gasSpec);
    RM_EXPECT(gasRes.ok);

    RM_EXPECT(!world.canUndo());
    RM_EXPECT(!world.canRedo());
    RM_EXPECT(world.saveUndoPoint());
    RM_EXPECT(world.canUndo());

    ElementSpec solidSpec{};
    solidSpec.id = 1;
    solidSpec.x = 60.0f;
    solidSpec.y = 60.0f;
    solidSpec.registerMaterialFirst = false;
    RM_EXPECT(loadElementImmediately(world, solidSpec).ok);
    RM_EXPECT(world.pool().activeCount() == 2);

    WorldSnapshot twoParticleSnap{};
    RM_EXPECT(world.captureSnapshot(twoParticleSnap));

    RM_EXPECT(world.undo() == WorldError::None);
    RM_EXPECT(world.pool().activeCount() == 1);

    RM_EXPECT(world.restoreSnapshot(twoParticleSnap) == WorldError::None);
    RM_EXPECT(world.pool().activeCount() == 2);

    RM_EXPECT(world.setGravityY(120.0f));
    RM_EXPECT(std::fabs(world.gravityY() - 120.0f) < 1e-4f);

    const std::size_t pushed = world.applyStreamImpulse(60.0f, 60.0f, 30.0f, 50.0f, -15.0f, false);
    RM_EXPECT(pushed >= 1);
    RM_EXPECT(world.totalStreamImpulses() >= 1);

    StreamPressureConfig sp{};
    sp.enabled = true;
    sp.centerX = 100.0f;
    sp.centerY = 100.0f;
    sp.radius = 50.0f;
    sp.pressureX = 20.0f;
    sp.pressureY = -10.0f;
    sp.falloffWithDistance = true;
    RM_EXPECT(world.setStreamPressure(sp));

    StepStats st = world.update(0.1);
    RM_EXPECT(st.substepsExecuted == 1);
    RM_EXPECT(st.streamImpulsesLastStep >= 1);

    ElementSpec radSpec{};
    radSpec.id = 4;
    radSpec.x = 120.0f;
    radSpec.y = 120.0f;
    radSpec.temperature = 300.0f;
    radSpec.registerMaterialFirst = false;
    InstantLoadResult radRes = loadElementImmediately(world, radSpec);
    RM_EXPECT(radRes.ok);

    world.stepFixed(1.0);
    const ParticleSlot* decayed = world.pool().get(radRes.slot);
    RM_EXPECT(decayed != nullptr);
    if (decayed != nullptr) {
        RM_EXPECT(decayed->material == 5);
        RM_EXPECT(std::fabs(decayed->temperature - 325.0f) < 1e-4f);
        RM_EXPECT(world.totalDecays() >= 1);
    }

    return failures;
}
