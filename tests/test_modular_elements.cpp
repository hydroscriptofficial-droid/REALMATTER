#include "materials/ElementTexture.hpp"
#include "materials/MaterialTable.hpp"
#include "materials/elements/ElementRegistry.hpp"
#include <cstdio>

int runModularElementsTests() {
    int failures = 0;

    const auto water = rm::materials::elements::createWaterElement("assets/textures/elements");
    const auto uranium = rm::materials::elements::createUraniumElement("assets/textures/elements");
    const auto plutonium = rm::materials::elements::createPlutoniumElement("assets/textures/elements");

    if (water.id != 66 || !water.texture.isValid() || water.texture.width != 4 || water.texture.height != 4) {
        std::printf("[FAIL] water element or water.rmtex failed to load\n");
        ++failures;
    }
    if (uranium.id != 136 || !uranium.texture.isValid() || uranium.texture.width != 4 || uranium.texture.height != 4) {
        std::printf("[FAIL] uranium element or uranium.rmtex failed to load\n");
        ++failures;
    }
    if (plutonium.id != 137 || !plutonium.texture.isValid() || plutonium.texture.width != 4 || plutonium.texture.height != 4) {
        std::printf("[FAIL] plutonium element or plutonium.rmtex failed to load\n");
        ++failures;
    }

    const auto chemicals = rm::materials::elements::createPeriodicTableChemicalElements("assets/textures/elements");
    if (chemicals.size() != 118) {
        std::printf("[FAIL] expected 118 periodic table elements, got %zu\n", chemicals.size());
        ++failures;
    }
    if (chemicals.front().symbol != "H" || chemicals.front().id != 201 ||
        chemicals.back().symbol != "Og" || chemicals.back().id != 318) {
        std::printf("[FAIL] periodic table boundary elements (H=201, Og=318) mismatch\n");
        ++failures;
    }

    rm::materials::MaterialTable table;
    const std::size_t registered = rm::materials::elements::registerAllModularElements(table, "assets/textures/elements");
    if (registered < 140 || !table.hasCustomMaterial(66) || !table.hasCustomMaterial(201) || !table.hasCustomMaterial(318)) {
        std::printf("[FAIL] registerAllModularElements registered only %zu elements\n", registered);
        ++failures;
    }

    const rm::materials::TextureRGBA sampledWater =
        rm::materials::resolveElementPixelColor(table, water.id, &water.texture, 0.0f, 0.0f);
    if (sampledWater.r != 0x1E || sampledWater.g != 0x90 || sampledWater.b != 0xFF || sampledWater.a != 0xFF) {
        std::printf("[FAIL] resolveElementPixelColor did not return expected water.rmtex pixel\n");
        ++failures;
    }

    const rm::materials::ElementTextureData missingTex =
        rm::materials::loadElementTextureFromFolder("nonexistent_element", "assets/textures/elements");
    if (missingTex.isValid()) {
        std::printf("[FAIL] nonexistent_element texture should not be valid\n");
        ++failures;
    }
    const rm::materials::TextureRGBA fallbackColor =
        rm::materials::resolveElementPixelColor(table, water.id, &missingTex, 2.5f, 3.5f);
    const rm::materials::TextureRGBA proceduralColor =
        table.sampleTextureColor(water.id, 2.5f, 3.5f);
    if (fallbackColor.r != proceduralColor.r || fallbackColor.g != proceduralColor.g ||
        fallbackColor.b != proceduralColor.b || fallbackColor.a != proceduralColor.a) {
        std::printf("[FAIL] fallback pixel color mismatch with procedural MaterialTable color\n");
        ++failures;
    }

    return failures;
}
