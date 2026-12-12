#include "materials/ElementTexture.hpp"
#include "materials/MaterialTable.hpp"
#include "materials/elements/ElementRegistry.hpp"
#include <cstdio>

int runModularElementsTests() {
    int failures = 0;

    // 1. ทดสอบโหลดธาตุแยกไฟล์ (water, uranium, plutonium) และไฟล์ .rmtex ของแต่ละตัว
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

    // 2. ทดสอบลงทะเบียนเข้า MaterialTable
    rm::materials::MaterialTable table;
    const std::size_t registered = rm::materials::elements::registerAllModularElements(table, "assets/textures/elements");
    if (registered != 3 || !table.hasCustomMaterial(66) || !table.hasCustomMaterial(136) || !table.hasCustomMaterial(137)) {
        std::printf("[FAIL] registerAllModularElements did not register all 3 elements\n");
        ++failures;
    }

    // 3. ทดสอบอ่านสีจากไฟล์ .rmtex จริง (พิกัด 0,0 ของ water ต้องเป็น #1E90FFFF)
    const rm::materials::TextureRGBA sampledWater =
        rm::materials::resolveElementPixelColor(table, water.id, &water.texture, 0.0f, 0.0f);
    if (sampledWater.r != 0x1E || sampledWater.g != 0x90 || sampledWater.b != 0xFF || sampledWater.a != 0xFF) {
        std::printf("[FAIL] resolveElementPixelColor did not return expected water.rmtex pixel\n");
        ++failures;
    }

    // 4. ทดสอบ Fallback เมื่อไม่มีไฟล์ texture (ต้องกลับไปใช้ sampleTextureColor ของ MaterialTable)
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
