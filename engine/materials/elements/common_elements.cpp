#include "materials/elements/ElementRegistry.hpp"

namespace rm::materials::elements {

namespace {

ElementEntry makeCommon(
    MaterialId id,
    const char* name,
    const char* symbol,
    ElementCategory cat,
    MaterialPhase phase,
    MaterialFlags flags,
    float grav,
    float drag,
    float spread,
    TexturePattern pat,
    TextureRGBA base,
    TextureRGBA accent,
    const std::string& textureDir,
    float maxLife = 0.0f) {
    ElementEntry e{};
    e.id = id;
    e.name = name;
    e.symbol = symbol;
    e.category = cat;

    MaterialDef def{};
    def.phase = phase;
    def.flags = flags;
    def.gravityScale = grav;
    def.drag = drag;
    def.restitution = 0.0f;
    def.conductivity = 0.40f;
    def.ambientCooling = 0.05f;
    def.spreadForce = spread;
    def.collisionRadius = 0.52f;
    def.defaultMaxLife = maxLife;
    def.texturePattern = pat;
    def.textureScale = 4.0f;
    def.textureSeed = static_cast<std::uint32_t>(id) * 31u + 7u;
    def.baseColor = base;
    def.accentColor = accent;

    e.definition = def;
    e.texture = loadElementTextureFromFolder(e.name, textureDir);
    return e;
}

} // namespace

std::vector<ElementEntry> createCommonSandboxElements(const std::string& textureDir) {
    std::vector<ElementEntry> list;
    list.reserve(36);

    // IDs 151..186
    list.push_back(makeCommon(151, "sand", "SND", ElementCategory::Basic, MaterialPhase::Solid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL, 1.1f, 0.02f, 2.0f,
        TexturePattern::Speckle, {230, 194, 122, 255}, {207, 164, 85, 255}, textureDir));

    list.push_back(makeCommon(152, "fire", "FIR", ElementCategory::Energy, MaterialPhase::Gas,
        MAT_FLAG_AMBIENT_COOLING, -0.55f, 0.08f, 16.0f,
        TexturePattern::Plasma, {255, 90, 0, 255}, {255, 220, 40, 255}, textureDir, 2.2f));

    list.push_back(makeCommon(153, "acid", "ACD", ElementCategory::Liquid, MaterialPhase::Liquid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL | MAT_FLAG_ELECTRIC, 0.95f, 0.03f, 15.0f,
        TexturePattern::Foam, {124, 252, 0, 255}, {191, 255, 0, 255}, textureDir));

    list.push_back(makeCommon(154, "lava", "LVA", ElementCategory::Liquid, MaterialPhase::Liquid,
        MAT_FLAG_CAN_FALL | MAT_FLAG_THERMAL_CONDUCTIVE, 0.75f, 0.08f, 8.0f,
        TexturePattern::Plasma, {207, 16, 32, 255}, {255, 140, 0, 255}, textureDir));

    list.push_back(makeCommon(155, "ice", "ICE", ElementCategory::Solid, MaterialPhase::Solid,
        MAT_FLAG_STATIC | MAT_FLAG_WALL | MAT_FLAG_MELTABLE, 0.0f, 0.0f, 0.0f,
        TexturePattern::Grid, {165, 242, 243, 255}, {224, 255, 255, 255}, textureDir));

    list.push_back(makeCommon(156, "steam", "STM", ElementCategory::Gas, MaterialPhase::Gas,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_FREEZABLE, -0.45f, 0.05f, 18.0f,
        TexturePattern::Foam, {220, 230, 240, 255}, {245, 250, 255, 255}, textureDir, 6.0f));

    list.push_back(makeCommon(157, "oil", "OIL", ElementCategory::Liquid, MaterialPhase::Liquid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL, 0.8f, 0.04f, 14.0f,
        TexturePattern::Striped, {95, 68, 42, 255}, {135, 98, 60, 255}, textureDir));

    list.push_back(makeCommon(158, "wood", "WOD", ElementCategory::Solid, MaterialPhase::Solid,
        MAT_FLAG_STATIC | MAT_FLAG_WALL, 0.0f, 0.0f, 0.0f,
        TexturePattern::Striped, {133, 94, 66, 255}, {101, 67, 33, 255}, textureDir));

    list.push_back(makeCommon(159, "stone", "STN", ElementCategory::Basic, MaterialPhase::Solid,
        MAT_FLAG_STATIC | MAT_FLAG_WALL, 0.0f, 0.0f, 0.0f,
        TexturePattern::Speckle, {128, 132, 135, 255}, {95, 98, 102, 255}, textureDir));

    list.push_back(makeCommon(160, "gunpowder", "GNP", ElementCategory::Basic, MaterialPhase::Solid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL, 1.05f, 0.02f, 1.5f,
        TexturePattern::Speckle, {68, 68, 76, 255}, {100, 100, 110, 255}, textureDir));

    list.push_back(makeCommon(161, "glass", "GLS", ElementCategory::Solid, MaterialPhase::Solid,
        MAT_FLAG_STATIC | MAT_FLAG_WALL, 0.0f, 0.0f, 0.0f,
        TexturePattern::Grid, {200, 235, 245, 255}, {235, 250, 255, 255}, textureDir));

    list.push_back(makeCommon(162, "salt", "SLT", ElementCategory::Basic, MaterialPhase::Solid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL, 1.05f, 0.02f, 2.0f,
        TexturePattern::Speckle, {245, 245, 248, 255}, {220, 225, 232, 255}, textureDir));

    list.push_back(makeCommon(163, "mud", "MUD", ElementCategory::Basic, MaterialPhase::Solid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL, 1.15f, 0.06f, 3.0f,
        TexturePattern::Speckle, {105, 74, 58, 255}, {78, 52, 40, 255}, textureDir));

    list.push_back(makeCommon(164, "smoke", "SMK", ElementCategory::Gas, MaterialPhase::Gas,
        MAT_FLAG_AMBIENT_COOLING, -0.3f, 0.06f, 14.0f,
        TexturePattern::Plasma, {110, 110, 118, 255}, {145, 145, 155, 255}, textureDir, 4.5f));

    list.push_back(makeCommon(165, "ash", "ASH", ElementCategory::Basic, MaterialPhase::Solid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL, 0.65f, 0.05f, 3.0f,
        TexturePattern::Speckle, {160, 160, 165, 255}, {120, 120, 125, 255}, textureDir));

    list.push_back(makeCommon(166, "plasma", "PLS", ElementCategory::Energy, MaterialPhase::Gas,
        MAT_FLAG_ELECTRIC | MAT_FLAG_THERMAL_CONDUCTIVE, 0.0f, 0.04f, 24.0f,
        TexturePattern::Plasma, {218, 112, 214, 255}, {138, 43, 226, 255}, textureDir, 1.6f));

    list.push_back(makeCommon(167, "c4", "C-4", ElementCategory::Energy, MaterialPhase::Solid,
        MAT_FLAG_STATIC | MAT_FLAG_WALL, 0.0f, 0.0f, 0.0f,
        TexturePattern::Grid, {180, 190, 140, 255}, {130, 140, 100, 255}, textureDir));

    list.push_back(makeCommon(168, "coolant", "CLT", ElementCategory::Liquid, MaterialPhase::Liquid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL | MAT_FLAG_THERMAL_CONDUCTIVE, 0.9f, 0.03f, 14.0f,
        TexturePattern::Foam, {0, 206, 209, 255}, {127, 255, 212, 255}, textureDir));

    list.push_back(makeCommon(169, "concrete", "CNC", ElementCategory::Solid, MaterialPhase::Solid,
        MAT_FLAG_STATIC | MAT_FLAG_WALL, 0.0f, 0.0f, 0.0f,
        TexturePattern::Grid, {150, 152, 155, 255}, {125, 127, 130, 255}, textureDir));

    list.push_back(makeCommon(170, "slime", "SLM", ElementCategory::Liquid, MaterialPhase::Liquid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL, 0.6f, 0.12f, 6.0f,
        TexturePattern::Foam, {50, 205, 50, 255}, {144, 238, 144, 255}, textureDir));

    list.push_back(makeCommon(171, "methane", "CH4", ElementCategory::Gas, MaterialPhase::Gas,
        MAT_FLAG_AMBIENT_COOLING, -0.4f, 0.04f, 20.0f,
        TexturePattern::Plasma, {176, 196, 222, 255}, {210, 225, 240, 255}, textureDir));

    list.push_back(makeCommon(172, "liquid_nitrogen", "LN2", ElementCategory::Liquid, MaterialPhase::Liquid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL | MAT_FLAG_THERMAL_CONDUCTIVE, 0.85f, 0.02f, 16.0f,
        TexturePattern::Foam, {173, 216, 230, 255}, {240, 248, 255, 255}, textureDir));

    list.push_back(makeCommon(173, "honey", "HNY", ElementCategory::Liquid, MaterialPhase::Liquid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL, 0.7f, 0.15f, 4.0f,
        TexturePattern::Striped, {235, 168, 25, 255}, {255, 205, 70, 255}, textureDir));

    list.push_back(makeCommon(174, "obsidian", "OBS", ElementCategory::Solid, MaterialPhase::Solid,
        MAT_FLAG_STATIC | MAT_FLAG_WALL, 0.0f, 0.0f, 0.0f,
        TexturePattern::Grid, {62, 42, 88, 255}, {102, 68, 140, 255}, textureDir));

    list.push_back(makeCommon(175, "steel", "STL", ElementCategory::Solid, MaterialPhase::Solid,
        MAT_FLAG_STATIC | MAT_FLAG_WALL | MAT_FLAG_THERMAL_CONDUCTIVE | MAT_FLAG_ELECTRIC, 0.0f, 0.0f, 0.0f,
        TexturePattern::Grid, {168, 178, 188, 255}, {120, 130, 140, 255}, textureDir));

    list.push_back(makeCommon(176, "bronze", "BRZ", ElementCategory::Solid, MaterialPhase::Solid,
        MAT_FLAG_STATIC | MAT_FLAG_WALL | MAT_FLAG_THERMAL_CONDUCTIVE | MAT_FLAG_ELECTRIC, 0.0f, 0.0f, 0.0f,
        TexturePattern::Grid, {205, 127, 50, 255}, {160, 95, 35, 255}, textureDir));

    list.push_back(makeCommon(177, "brass", "BRS", ElementCategory::Solid, MaterialPhase::Solid,
        MAT_FLAG_STATIC | MAT_FLAG_WALL | MAT_FLAG_THERMAL_CONDUCTIVE | MAT_FLAG_ELECTRIC, 0.0f, 0.0f, 0.0f,
        TexturePattern::Grid, {212, 175, 55, 255}, {175, 140, 40, 255}, textureDir));

    list.push_back(makeCommon(178, "charcoal", "CHC", ElementCategory::Basic, MaterialPhase::Solid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL, 0.9f, 0.03f, 1.5f,
        TexturePattern::Speckle, {54, 54, 58, 255}, {82, 82, 88, 255}, textureDir));

    list.push_back(makeCommon(179, "snow", "SNW", ElementCategory::Basic, MaterialPhase::Solid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL | MAT_FLAG_MELTABLE, 0.55f, 0.06f, 2.0f,
        TexturePattern::Speckle, {240, 248, 255, 255}, {210, 230, 248, 255}, textureDir));

    list.push_back(makeCommon(180, "clay", "CLY", ElementCategory::Basic, MaterialPhase::Solid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL, 1.1f, 0.04f, 2.0f,
        TexturePattern::Speckle, {178, 132, 108, 255}, {148, 105, 84, 255}, textureDir));

    list.push_back(makeCommon(181, "brick", "BRK", ElementCategory::Solid, MaterialPhase::Solid,
        MAT_FLAG_STATIC | MAT_FLAG_WALL, 0.0f, 0.0f, 0.0f,
        TexturePattern::Grid, {178, 72, 56, 255}, {140, 52, 40, 255}, textureDir));

    list.push_back(makeCommon(182, "rubber", "RBR", ElementCategory::Solid, MaterialPhase::Solid,
        MAT_FLAG_STATIC | MAT_FLAG_WALL, 0.0f, 0.0f, 0.0f,
        TexturePattern::Solid, {64, 68, 74, 255}, {48, 52, 58, 255}, textureDir));

    list.push_back(makeCommon(183, "plastic", "PLS2", ElementCategory::Solid, MaterialPhase::Solid,
        MAT_FLAG_STATIC | MAT_FLAG_WALL, 0.0f, 0.0f, 0.0f,
        TexturePattern::Solid, {235, 110, 145, 255}, {200, 80, 115, 255}, textureDir));

    list.push_back(makeCommon(184, "ethanol", "ETH", ElementCategory::Liquid, MaterialPhase::Liquid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL, 0.82f, 0.02f, 16.0f,
        TexturePattern::Foam, {195, 225, 245, 255}, {225, 242, 255, 255}, textureDir));

    list.push_back(makeCommon(185, "ammonia", "NH3", ElementCategory::Gas, MaterialPhase::Gas,
        MAT_FLAG_AMBIENT_COOLING, -0.35f, 0.04f, 19.0f,
        TexturePattern::Plasma, {165, 235, 215, 255}, {200, 250, 235, 255}, textureDir));

    list.push_back(makeCommon(186, "thermite", "THM", ElementCategory::Energy, MaterialPhase::Solid,
        MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL, 1.25f, 0.02f, 1.5f,
        TexturePattern::Speckle, {165, 65, 42, 255}, {215, 95, 55, 255}, textureDir));

    return list;
}

} // namespace rm::materials::elements
