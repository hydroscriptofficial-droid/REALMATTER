#include "materials/ElementTexture.hpp"
#include "materials/MaterialTable.hpp"
#include "materials/ReactionSystem.hpp"
#include "materials/elements/ElementRegistry.hpp"
#include "simulation/SimulationWorld.hpp"
#include <cstdio>

int runModularElementsTests() {
    int failures = 0;

    const auto rads = rm::materials::elements::createRadioactiveElements("assets/textures/elements");
    if (rads.size() < 20) {
        std::printf("[FAIL] expected at least 20 radioactive elements, got %zu\n", rads.size());
        ++failures;
    }

    const auto all = rm::materials::elements::buildAllModularElements("assets/textures/elements");
    if (all.size() < 150) {
        std::printf("[FAIL] expected at least 150 total elements, got %zu\n", all.size());
        ++failures;
    }

    rm::materials::MaterialTable table;
    const std::size_t registered = rm::materials::elements::registerAllModularElements(table, "assets/textures/elements");
    if (registered != all.size() || !table.hasCustomMaterial(134) || !table.hasCustomMaterial(135) ||
        !table.hasCustomMaterial(136) || !table.hasCustomMaterial(328)) {
        std::printf("[FAIL] failed registering proton, neutron, or radioactive elements\n");
        ++failures;
    }

    // ทดสอบปฏิกิริยานิวเคลียร์: ยิง neutron (135) ใส่ uranium (136)
    rm::simulation::SimulationWorld world;
    rm::simulation::WorldConfig cfg{};
    cfg.width = 64.0f;
    cfg.height = 64.0f;
    cfg.cellSize = 4.0f;
    cfg.maxParticles = 512;
    cfg.payloadBudgetBytes = 512u * rm::particles::ParticlePool::bytesPerSlot();
    world.initialize(cfg);
    (void)rm::materials::elements::registerAllModularElements(world.materialsMutable(), "assets/textures/elements");

    rm::particles::ParticleSlot uSlot{};
    uSlot.x = 32.0f;
    uSlot.y = 32.0f;
    uSlot.material = 136; // uranium
    uSlot.active = 1;
    (void)world.spawnParticle(uSlot, nullptr);

    rm::particles::ParticleSlot nSlot{};
    nSlot.x = 32.5f;
    nSlot.y = 32.0f;
    nSlot.material = 135; // neutron
    nSlot.active = 1;
    (void)world.spawnParticle(nSlot, nullptr);

    std::uint64_t rng = 123456789ULL;
    world.update(0.016);
    const auto rStats = rm::materials::processAllElementReactions(world, 0.016f, rng);
    if (rStats.nuclearReactions == 0 || world.pool().activeCount() <= 2) {
        std::printf("[FAIL] neutron + uranium fission reaction did not trigger chain spawn\n");
        ++failures;
    }

    return failures;
}
