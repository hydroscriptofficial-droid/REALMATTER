#include "materials/elements/ElementRegistry.hpp"

namespace rm::materials::elements {

ElementEntry createProtonElement(const std::string& textureDir) {
    ElementEntry entry{};
    entry.id = 134;
    entry.name = "proton";
    entry.symbol = "p+";
    entry.category = ElementCategory::Subatomic;
    entry.atomicNumber = 1;

    MaterialDef def{};
    def.phase = MaterialPhase::Gas;
    def.flags = MAT_FLAG_ELECTRIC | MAT_FLAG_THERMAL_CONDUCTIVE;
    def.gravityScale = 0.0f;
    def.drag = 0.005f;
    def.restitution = 0.20f;
    def.conductivity = 0.9f;
    def.ambientCooling = 0.01f;
    def.spreadForce = 12.0f;
    def.collisionRadius = 0.50f;
    def.electricCharge = 1.0f;
    def.electricConductivity = 1.0f;
    def.defaultMaxLife = 8.0f;
    def.texturePattern = TexturePattern::Plasma;
    def.textureScale = 2.0f;
    def.textureSeed = 101u;
    def.baseColor = TextureRGBA{255, 46, 99, 255};
    def.accentColor = TextureRGBA{255, 220, 230, 255};

    entry.definition = def;
    entry.texture = loadElementTextureFromFolder(entry.name, textureDir);
    return entry;
}

} // namespace rm::materials::elements
