#include "materials/elements/ElementRegistry.hpp"

namespace rm::materials::elements {

ElementEntry createWaterElement(const std::string& textureDir) {
    ElementEntry entry{};
    entry.id = 66;
    entry.name = "water";
    entry.symbol = "H2O";
    entry.category = ElementCategory::Liquid;

    MaterialDef def{};
    def.phase = MaterialPhase::Liquid;
    def.flags = MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL | MAT_FLAG_THERMAL_CONDUCTIVE;
    def.gravityScale = 0.95f;
    def.drag = 0.03f;
    def.restitution = 0.05f;
    def.conductivity = 0.45f;
    def.ambientCooling = 0.08f;
    def.spreadForce = 14.0f;
    def.collisionRadius = 1.2f;
    def.freezeTemperature = 273.15f;
    def.meltTemperature = 373.15f;
    def.texturePattern = TexturePattern::Foam;
    def.textureScale = 4.0f;
    def.textureSeed = 1001u;
    def.baseColor = TextureRGBA{30, 144, 255, 255};
    def.accentColor = TextureRGBA{92, 214, 255, 255};

    entry.definition = def;
    entry.texture = loadElementTextureFromFolder(entry.name, textureDir);
    return entry;
}

} // namespace rm::materials::elements
