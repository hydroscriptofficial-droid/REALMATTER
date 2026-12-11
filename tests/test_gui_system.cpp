#include "gui/GuiSystem.hpp"
#include <cstdio>

#define RM_EXPECT(cond) do { \
    if (!(cond)) { \
        std::printf("[FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        ++failures; \
    } \
} while (0)

int runGuiSystemTests() {
    int failures = 0;
    using namespace rm::gui;
    using namespace rm::simulation;
    using namespace rm::particles;
    using namespace rm::materials;

    WorldConfig wcfg{};
    wcfg.width = 200.0f;
    wcfg.height = 150.0f;
    wcfg.cellSize = 25.0f;
    wcfg.maxCellCapacity = 32;
    wcfg.gravityY = 0.0f;
    wcfg.maxParticles = 64;
    wcfg.payloadBudgetBytes = 64u * ParticlePool::bytesPerSlot();
    wcfg.stepConfig = StepConfig{0.1, 0.5, 4};

    SimulationWorld world;
    RM_EXPECT(world.initialize(wcfg) == WorldError::None);

    MaterialDef mat1{};
    mat1.phase = MaterialPhase::Solid;
    mat1.collisionRadius = 2.0f;
    RM_EXPECT(world.registerMaterial(1, mat1));

    MaterialDef mat4{};
    mat4.phase = MaterialPhase::Radioactive;
    mat4.collisionRadius = 2.0f;
    RM_EXPECT(world.registerMaterial(4, mat4));

    GuiConfig gcfg{};
    gcfg.viewportWidth = 720;
    gcfg.viewportHeight = 360;
    gcfg.toolbarHeight = 44.0f;
    gcfg.spawnX = 100.0f;
    gcfg.spawnY = 75.0f;

    GuiSystem gui;
    RM_EXPECT(gui.initialize(gcfg));
    gui.setupDefaultControls();
    RM_EXPECT(gui.buttonCount() == 14);
    RM_EXPECT(gui.framebuffer().size() == 720u * 360u);

    RM_EXPECT(gui.pointerDown(195.0f, 15.0f) != INVALID_BUTTON_ID);
    GuiAction actSpawn = gui.pointerUp(195.0f, 15.0f, world);
    RM_EXPECT(actSpawn == GuiAction::SpawnElement);
    RM_EXPECT(world.pool().activeCount() == 1);

    RM_EXPECT(gui.pointerDown(299.0f, 15.0f) != INVALID_BUTTON_ID);
    GuiAction actUndo = gui.pointerUp(299.0f, 15.0f, world);
    RM_EXPECT(actUndo == GuiAction::UndoState);
    RM_EXPECT(world.pool().activeCount() == 0);

    RM_EXPECT(gui.pointerDown(349.0f, 15.0f) != INVALID_BUTTON_ID);
    GuiAction actRedo = gui.pointerUp(349.0f, 15.0f, world);
    RM_EXPECT(actRedo == GuiAction::RedoState);
    RM_EXPECT(world.pool().activeCount() == 1);

    RM_EXPECT(gui.pointerDown(20.0f, 15.0f) != INVALID_BUTTON_ID);
    GuiAction actPause = gui.pointerUp(20.0f, 15.0f, world);
    RM_EXPECT(actPause == GuiAction::TogglePause);
    RM_EXPECT(gui.isPaused());

    GuiFrameSummary sum = gui.tickAndRender(world, 0.1);
    RM_EXPECT(sum.paused);
    RM_EXPECT(sum.substepsExecuted == 0);
    RM_EXPECT(sum.activeParticles == 1);

    return failures;
}
