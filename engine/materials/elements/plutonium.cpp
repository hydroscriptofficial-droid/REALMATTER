#include "materials/elements/ElementRegistry.hpp"

namespace rm::materials::elements {

ElementEntry createPlutoniumElement(const std::string& textureDir) {
    ElementEntry entry{};
    entry.id = 137;
    entry.name = "plutonium";
    entry.symbol = "Pu-239";
    entry.category = ElementCategory::Radioactive;
    entry.atomicNumber = 94;

    MaterialDef def{};
    def.phase = MaterialPhase::Radioactive;
    def.flags = MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_RADIOACTIVE | MAT_FLAG_CAN_FALL | MAT_FLAG_THERMAL_CONDUCTIVE;
    def.gravityScale = 1.25f;
    def.drag = 0.03f;
    def.restitution = 0.0f;
    def.conductivity = 0.7f;
    def.ambientCooling = 0.02f;
    def.collisionRadius = 0.52f;
    def.meltTemperature = 912.5f;
    def.decayRate = 0.012f;
    def.decayToMaterial = 282;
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

} // namespace rm::materials::elements
