#include "core/Version.hpp"
#include "simulation/SimulationWorld.hpp"
#include <cstdio>
#include <cstring>

#define RM_EXPECT(cond) do { \
    if (!(cond)) { \
        std::printf("[FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        ++failures; \
    } \
} while (0)

int runV200FeatureTests() {
    int failures = 0;
    using namespace rm::core;
    using namespace rm::simulation;
    using namespace rm::particles;

    const EngineVersion ver = getEngineVersion();
    RM_EXPECT(ver.major == 2 && ver.minor == 0 && ver.patch == 0);
    RM_EXPECT(std::strcmp(getEngineVersionString(), "2.0.0") == 0);

    const SimpleApkBuildInfo apk = getSimpleApkBuildInfo();
    RM_EXPECT(apk.versionCode == 200u);
    RM_EXPECT(apk.simpleTestMode);
    RM_EXPECT(apk.fullGameAndGuiAtV5);

    char tagBuf[64]{};
    const std::size_t n = formatReleaseTag(tagBuf, sizeof(tagBuf));
    RM_EXPECT(n > 0);
    RM_EXPECT(std::strcmp(tagBuf, "v2.0.0-github-apk") == 0);

    WorldConfig cfg{};
    cfg.width = 128.0f;
    cfg.height = 128.0f;
    cfg.cellSize = 16.0f;
    cfg.maxCellCapacity = 32;
    cfg.maxParticles = 32;
    cfg.payloadBudgetBytes = 32u * ParticlePool::bytesPerSlot();
    cfg.stepConfig = StepConfig{0.1, 0.5, 4};

    SimulationWorld world;
    RM_EXPECT(world.initialize(cfg) == WorldError::None);
    WorldSnapshot snap{};
    RM_EXPECT(world.captureSnapshot(snap));
    RM_EXPECT(snap.majorVersion == 2 && snap.minorVersion == 0 && snap.patchVersion == 0);

    return failures;
}
