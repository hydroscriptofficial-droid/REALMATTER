#include "materials/elements/ElementRegistry.hpp"

namespace rm::materials::elements {

ElementEntry createPlutoniumElement(const std::string& textureDir) {
    ElementEntry entry{};
    entry.id = 137;
    entry.name = "plutonium";

    MaterialDef def{};
    def.phase = MaterialPhase::Radioactive;
    def.flags = MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_RADIOACTIVE | MAT_FLAG_CAN_FALL | MAT_FLAG_THERMAL_CONDUCTIVE;
    def.gravityScale = 1.2f;
    def.drag = 0.02f;
    def.restitution = 0.1f;
    def.conductivity = 0.7f;
    def.ambientCooling = 0.02f;
    def.collisionRadius = 1.5f;
    def.meltTemperature = 912.5f;
    def.decayRate = 0.35f;
    def.decayHeatRelease = 38.0f;
    def.texturePattern = TexturePattern::Plasma;
    def.textureScale = 4.0f;
    def.textureSeed = 239u;
    def.baseColor = TextureRGBA{0, 229, 255, 255};
    def.accentColor = TextureRGBA{224, 247, 250, 255};

    entry.definition = def;
    entry.texture = loadElementTextureFromFolder(entry.name, textureDir);
    return entry;
}

std::size_t registerAllModularElements(
    MaterialTable& table,
    const std::string& textureDir) {
    const ElementEntry entries[] = {
        createWaterElement(textureDir),
        createUraniumElement(textureDir),
        createPlutoniumElement(textureDir)
    };

    std::size_t count = 0;
    for (const auto& e : entries) {
        if (table.setMaterial(e.id, e.definition)) {
            ++count;
        }
    }
    return count;
}

} // namespace rm::materials::elements
