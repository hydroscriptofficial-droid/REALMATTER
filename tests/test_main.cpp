#include <cstdio>

int runMemoryBudgetTests();
int runParticlePoolTests();
int runSpatialGridTests();
int runMaterialTableTests();
int runElementLoaderTests();
int runModularElementsTests();
int runSimulationWorldTests();
int runGuiSystemTests();
int runV150FeatureTests();
int runV170FeatureTests();
int runV200FeatureTests();

int main() {
    int failures = 0;
    failures += runMemoryBudgetTests();
    failures += runParticlePoolTests();
    failures += runSpatialGridTests();
    failures += runMaterialTableTests();
    failures += runElementLoaderTests();
    failures += runModularElementsTests();
    failures += runSimulationWorldTests();
    failures += runGuiSystemTests();
    failures += runV150FeatureTests();
    failures += runV170FeatureTests();
    failures += runV200FeatureTests();

    if (failures == 0) {
        std::printf("[PASS] REALMATTER v2.0.0 all test suites passed.\n");
        return 0;
    }
    std::printf("[FAIL] REALMATTER v2.0.0 total failures: %d\n", failures);
    return 1;
}
