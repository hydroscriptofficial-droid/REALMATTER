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

int runV170FeatureTests() {
    int failures = 0;
    using namespace rm::simulation;
    using namespace rm::materials;
    using namespace rm::particles;

    const std::size_t added = MaterialTable().populateStandard150Elements();
    RM_EXPECT(added == ELEMENT_CATALOG_COUNT);
    RM_EXPECT(ELEMENT_CATALOG_COUNT == 150);

    WorldConfig cfg{};
    cfg.width = 240.0f;
    cfg.height = 240.0f;
    cfg.cellSize = 20.0f;
    cfg.maxCellCapacity = 64;
    cfg.gravityY = 0.0f;
    cfg.thermalExchangeRadius = 12.0f;
    cfg.enableCollisions = true;
    cfg.enableElectric = true;
    cfg.maxParticles = 256;
    cfg.payloadBudgetBytes = 256u * ParticlePool::bytesPerSlot();
    cfg.stepConfig = StepConfig{0.1, 0.5, 4};

    SimulationWorld world;
    RM_EXPECT(world.initialize(cfg) == WorldError::None);
    const std::size_t popCount = world.materialsMutable().populateStandard150Elements();
    RM_EXPECT(popCount == 150);

    const TextureRGBA texA = world.materials().sampleTextureColor(66, 12.0f, 18.0f);
    const TextureRGBA texB = world.materials().sampleTextureColor(66, 90.0f, 45.0f);
    RM_EXPECT(texA.a == 255 && texB.a == 255);

    ParticleSlot wallSlot{};
    wallSlot.x = 120.0f;
    wallSlot.y = 120.0f;
    wallSlot.mass = 10.0f;
    wallSlot.material = 1;
    SlotIndex wallIdx = world.spawnParticle(wallSlot);
    RM_EXPECT(wallIdx != INVALID_SLOT);

    RM_EXPECT(setCanfallnableMaterial(world, 20, true));
    RM_EXPECT(isCanfallnableMaterial(world, 20));
    InstantLoadResult fallRes = spawnCanfallnableElement(world, 20, 80.0f, 80.0f, 0.0f, 0.0f);
    RM_EXPECT(fallRes.ok);
    RM_EXPECT(countCanfallnableActiveParticles(world) == 1);

    AirPressureConfig air{};
    air.enabled = true;
    air.ambientPressure = 101.325f;
    air.centerX = 80.0f;
    air.centerY = 80.0f;
    air.radius = 40.0f;
    air.pressureX = 50.0f;
    air.pressureY = -10.0f;
    air.radialPressure = 20.0f;
    air.falloffWithDistance = false;
    RM_EXPECT(world.setAirPressure(air));
    RM_EXPECT(world.sampleAirPressureAt(80.0f, 80.0f) > 101.325f);

    MaterialDef posElec{};
    posElec.phase = MaterialPhase::Gas;
    posElec.gravityScale = 0.0f;
    posElec.collisionRadius = 1.0f;
    posElec.electricCharge = 2.0f;
    posElec.electricConductivity = 0.5f;
    posElec.flags = MAT_FLAG_ELECTRIC;
    RM_EXPECT(world.registerMaterial(201, posElec));

    MaterialDef negElec = posElec;
    negElec.electricCharge = -2.0f;
    RM_EXPECT(world.registerMaterial(202, negElec));

    ParticleSlot e1{};
    e1.x = 40.0f;
    e1.y = 40.0f;
    e1.mass = 1.0f;
    e1.material = 201;
    RM_EXPECT(world.spawnParticle(e1) != INVALID_SLOT);

    ParticleSlot e2{};
    e2.x = 46.0f;
    e2.y = 40.0f;
    e2.mass = 1.0f;
    e2.material = 202;
    RM_EXPECT(world.spawnParticle(e2) != INVALID_SLOT);

    StepStats st = world.update(0.1);
    RM_EXPECT(st.substepsExecuted == 1);
    RM_EXPECT(st.airPressureImpulsesLastStep >= 1);
    RM_EXPECT(st.pushedFallableLastStep >= 1);
    RM_EXPECT(world.totalPushedFallable() >= 1);
    RM_EXPECT(st.electricInteractionsLastStep >= 1);
    RM_EXPECT(world.totalElectricInteractions() >= 1);

    return failures;
}
