#include "materials/elements/ElementRegistry.hpp"

namespace rm::materials::elements {

ElementEntry createUraniumElement(const std::string& textureDir) {
    ElementEntry entry{};
    entry.id = 136;
    entry.name = "uranium";
    entry.symbol = "U-235";
    entry.category = ElementCategory::Radioactive;
    entry.atomicNumber = 92;

    MaterialDef def{};
    def.phase = MaterialPhase::Radioactive;
    def.flags = MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_RADIOACTIVE | MAT_FLAG_CAN_FALL | MAT_FLAG_THERMAL_CONDUCTIVE;
    def.gravityScale = 1.2f;
    def.drag = 0.03f;
    def.restitution = 0.0f;
    def.conductivity = 0.65f;
    def.ambientCooling = 0.03f;
    def.collisionRadius = 0.52f;
    def.meltTemperature = 1405.0f;
    def.decayRate = 0.008f;
    def.decayToMaterial = 282;
    def.decayHeatRelease = 22.0f;
    def.texturePattern = TexturePattern::Speckle;
    def.textureScale = 4.0f;
    def.textureSeed = 235u;
    def.baseColor = TextureRGBA{57, 255, 20, 255};
    def.accentColor = TextureRGBA{174, 234, 0, 255};

    entry.definition = def;
    entry.texture = loadElementTextureFromFolder(entry.name, textureDir);
    return entry;
}

} // namespace rm::materials::elements
