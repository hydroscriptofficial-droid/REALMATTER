#include "materials/MaterialTable.hpp"
#include <cstdio>

#define RM_EXPECT(cond) do { \
    if (!(cond)) { \
        std::printf("[FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        ++failures; \
    } \
} while (0)

int runMaterialTableTests() {
    int failures = 0;
    using namespace rm::materials;

    MaterialTable table;
    RM_EXPECT(table.customCount() == 0);

    MaterialDef ice{};
    ice.gravityScale = 0.5f;
    ice.drag = 0.1f;
    ice.restitution = 0.3f;
    ice.collisionRadius = 2.0f;
    ice.meltTemperature = 273.15f;
    ice.latentHeatMelt = 15.0f;
    ice.meltToMaterial = 2;
    ice.phase = MaterialPhase::Solid;
    ice.flags = MAT_FLAG_MELTABLE;

    RM_EXPECT(table.setMaterial(1, ice));
    RM_EXPECT(table.hasCustomMaterial(1));
    RM_EXPECT(table.customCount() == 1);
    RM_EXPECT(table.getMaterial(1).meltToMaterial == 2);
    RM_EXPECT(table.getMaterial(1).latentHeatMelt == 15.0f);
    RM_EXPECT(table.getMaterial(1).phase == MaterialPhase::Solid);

    MaterialDef invalid = ice;
    invalid.latentHeatMelt = -5.0f;
    RM_EXPECT(!table.setMaterial(2, invalid));

    table.resetDefaults();
    RM_EXPECT(table.customCount() == 0);

    return failures;
}
