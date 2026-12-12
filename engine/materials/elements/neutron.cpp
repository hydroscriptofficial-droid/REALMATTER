#include "materials/elements/ElementRegistry.hpp"

namespace rm::materials::elements {

ElementEntry createNeutronElement(const std::string& textureDir) {
    ElementEntry entry{};
    entry.id = 135;
    entry.name = "neutron";
    entry.symbol = "n0";
    entry.category = ElementCategory::Subatomic;

    MaterialDef def{};
    def.phase = MaterialPhase::Gas;
    def.flags = MAT_FLAG_THERMAL_CONDUCTIVE;
    def.gravityScale = 0.0f;
    def.drag = 0.002f;
    def.restitution = 0.98f;
    def.conductivity = 0.85f;
    def.ambientCooling = 0.01f;
    def.spreadForce = 40.0f;
    def.collisionRadius = 0.50f;
    def.electricCharge = 0.0f;
    def.defaultMaxLife = 9.0f;
    def.texturePattern = TexturePattern::Plasma;
    def.textureScale = 2.0f;
    def.textureSeed = 102u;
    def.baseColor = TextureRGBA{0, 245, 212, 255};
    def.accentColor = TextureRGBA{210, 255, 250, 255};

    entry.definition = def;
    entry.texture = loadElementTextureFromFolder(entry.name, textureDir);
    return entry;
}

} // namespace rm::materials::elements
