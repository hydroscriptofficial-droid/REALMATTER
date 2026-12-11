#include "materials/MaterialTable.hpp"
#include <algorithm>
#include <cmath>

namespace rm::materials {

namespace {

std::uint32_t hashCoord(int ix, int iy, std::uint32_t seed) noexcept {
    std::uint32_t h = seed ^ (static_cast<std::uint32_t>(ix) * 374761393u) ^
                      (static_cast<std::uint32_t>(iy) * 668265263u);
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

std::uint8_t blendChannel(std::uint8_t a, std::uint8_t b, float t) noexcept {
    const float clamped = std::clamp(t, 0.0f, 1.0f);
    const float val = static_cast<float>(a) * (1.0f - clamped) + static_cast<float>(b) * clamped;
    return static_cast<std::uint8_t>(std::clamp(std::round(val), 0.0f, 255.0f));
}

} // namespace

MaterialDef MaterialTable::defaultMaterialDef() noexcept {
    MaterialDef def{};
    def.gravityScale = 1.0f;
    def.drag = 0.0f;
    def.restitution = 0.0f;
    def.conductivity = 0.0f;
    def.ambientCooling = 0.0f;
    def.defaultMaxLife = 0.0f;
    def.collisionRadius = 1.0f;
    def.meltTemperature = 0.0f;
    def.freezeTemperature = 0.0f;
    def.latentHeatMelt = 0.0f;
    def.latentHeatFreeze = 0.0f;
    def.decayRate = 0.0f;
    def.decayHeatRelease = 0.0f;
    def.spreadForce = 0.0f;
    def.electricCharge = 0.0f;
    def.electricConductivity = 0.0f;
    def.textureScale = 4.0f;
    def.textureSeed = 1u;
    def.meltToMaterial = DEFAULT_MATERIAL_ID;
    def.freezeToMaterial = DEFAULT_MATERIAL_ID;
    def.decayToMaterial = DEFAULT_MATERIAL_ID;
    def.phase = MaterialPhase::Solid;
    def.texturePattern = TexturePattern::Solid;
    def.flags = MAT_FLAG_AMBIENT_COOLING;
    def.baseColor = TextureRGBA{170, 175, 185, 255};
    def.accentColor = TextureRGBA{110, 118, 130, 255};
    return def;
}

bool MaterialTable::isValidDef(const MaterialDef& def) noexcept {
    if (!std::isfinite(def.gravityScale)) {
        return false;
    }
    if (!std::isfinite(def.drag) || def.drag < 0.0f || def.drag > 1.0f) {
        return false;
    }
    if (!std::isfinite(def.restitution) || def.restitution < 0.0f || def.restitution > 1.0f) {
        return false;
    }
    if (!std::isfinite(def.conductivity) || def.conductivity < 0.0f || def.conductivity > 1.0f) {
        return false;
    }
    if (!std::isfinite(def.ambientCooling) || def.ambientCooling < 0.0f || def.ambientCooling > 1.0f) {
        return false;
    }
    if (!std::isfinite(def.defaultMaxLife) || def.defaultMaxLife < 0.0f) {
        return false;
    }
    if (!std::isfinite(def.collisionRadius) || def.collisionRadius < 0.0f) {
        return false;
    }
    if (!std::isfinite(def.meltTemperature) || !std::isfinite(def.freezeTemperature)) {
        return false;
    }
    if (!std::isfinite(def.latentHeatMelt) || def.latentHeatMelt < 0.0f ||
        !std::isfinite(def.latentHeatFreeze) || def.latentHeatFreeze < 0.0f) {
        return false;
    }
    if (!std::isfinite(def.decayRate) || def.decayRate < 0.0f || def.decayRate > 1.0f) {
        return false;
    }
    if (!std::isfinite(def.decayHeatRelease) || def.decayHeatRelease < 0.0f) {
        return false;
    }
    if (!std::isfinite(def.spreadForce) || def.spreadForce < 0.0f) {
        return false;
    }
    if (!std::isfinite(def.electricCharge) ||
        !std::isfinite(def.electricConductivity) ||
        def.electricConductivity < 0.0f || def.electricConductivity > 1.0f) {
        return false;
    }
    if (!std::isfinite(def.textureScale) || def.textureScale <= 0.0f) {
        return false;
    }
    if (static_cast<std::size_t>(def.meltToMaterial) >= MAX_MATERIALS ||
        static_cast<std::size_t>(def.freezeToMaterial) >= MAX_MATERIALS ||
        static_cast<std::size_t>(def.decayToMaterial) >= MAX_MATERIALS) {
        return false;
    }
    const std::uint8_t p = static_cast<std::uint8_t>(def.phase);
    if (p > static_cast<std::uint8_t>(MaterialPhase::Wall)) {
        return false;
    }
    const std::uint8_t tp = static_cast<std::uint8_t>(def.texturePattern);
    if (tp > static_cast<std::uint8_t>(TexturePattern::Foam)) {
        return false;
    }
    return true;
}

MaterialTable::MaterialTable() noexcept {
    resetDefaults();
}

void MaterialTable::resetDefaults() noexcept {
    const MaterialDef base = defaultMaterialDef();
    for (std::size_t i = 0; i < MAX_MATERIALS; ++i) {
        table_[i] = base;
        custom_[i] = false;
    }
    customCount_ = 0;
}

std::size_t MaterialTable::populateStandard150Elements() noexcept {
    std::size_t registered = 0;
    for (std::size_t idx = 1; idx <= ELEMENT_CATALOG_COUNT; ++idx) {
        const auto id = static_cast<MaterialId>(idx);
        MaterialDef def = defaultMaterialDef();
        const auto u = static_cast<std::uint32_t>(idx);

        if (idx <= 15) {
            def.phase = MaterialPhase::Wall;
            def.flags = MAT_FLAG_STATIC | MAT_FLAG_WALL;
            def.gravityScale = 0.0f;
            def.restitution = 0.2f;
            def.collisionRadius = 2.0f;
            def.texturePattern = TexturePattern::Grid;
            def.baseColor = TextureRGBA{95, 102, 112, 255};
            def.accentColor = TextureRGBA{60, 66, 76, 255};
        } else if (idx <= 65) {
            def.phase = MaterialPhase::Solid;
            const bool fallable = (idx % 2 == 0);
            def.flags = MAT_FLAG_AMBIENT_COOLING |
                        (fallable ? MAT_FLAG_CAN_FALL : MAT_FLAG_NONE) |
                        ((idx % 5 == 0) ? MAT_FLAG_ELECTRIC : MAT_FLAG_NONE);
            def.gravityScale = fallable ? 1.0f : 0.2f;
            def.drag = fallable ? 0.02f : 0.1f;
            def.restitution = 0.15f;
            def.collisionRadius = 1.5f;
            def.electricCharge = ((idx % 5 == 0) ? ((idx % 10 == 0) ? 1.0f : -1.0f) : 0.0f);
            def.electricConductivity = ((idx % 5 == 0) ? 0.4f : 0.0f);
            def.texturePattern = (idx % 3 == 0) ? TexturePattern::Speckle : TexturePattern::Solid;
            def.baseColor = TextureRGBA{
                static_cast<std::uint8_t>(110 + ((u * 29u) % 120u)),
                static_cast<std::uint8_t>(100 + ((u * 47u) % 120u)),
                static_cast<std::uint8_t>(90 + ((u * 61u) % 120u)),
                255};
            def.accentColor = TextureRGBA{
                static_cast<std::uint8_t>(70 + ((u * 19u) % 90u)),
                static_cast<std::uint8_t>(70 + ((u * 37u) % 90u)),
                static_cast<std::uint8_t>(80 + ((u * 53u) % 90u)),
                255};
        } else if (idx <= 105) {
            def.phase = MaterialPhase::Liquid;
            def.flags = MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL |
                        ((idx % 4 == 0) ? MAT_FLAG_ELECTRIC : MAT_FLAG_NONE);
            def.gravityScale = 0.9f;
            def.drag = 0.04f;
            def.restitution = 0.05f;
            def.spreadForce = 12.0f;
            def.collisionRadius = 1.25f;
            def.electricCharge = ((idx % 4 == 0) ? 0.5f : 0.0f);
            def.electricConductivity = ((idx % 4 == 0) ? 0.6f : 0.0f);
            def.texturePattern = (idx % 2 == 0) ? TexturePattern::Foam : TexturePattern::Striped;
            def.baseColor = TextureRGBA{
                static_cast<std::uint8_t>(30 + ((u * 17u) % 80u)),
                static_cast<std::uint8_t>(110 + ((u * 31u) % 120u)),
                static_cast<std::uint8_t>(180 + ((u * 13u) % 70u)),
                255};
            def.accentColor = TextureRGBA{
                static_cast<std::uint8_t>(60 + ((u * 23u) % 90u)),
                static_cast<std::uint8_t>(150 + ((u * 29u) % 100u)),
                static_cast<std::uint8_t>(210 + ((u * 11u) % 45u)),
                255};
        } else if (idx <= 135) {
            def.phase = MaterialPhase::Gas;
            def.flags = MAT_FLAG_AMBIENT_COOLING |
                        ((idx % 3 == 0) ? MAT_FLAG_CAN_FALL : MAT_FLAG_NONE) |
                        ((idx % 6 == 0) ? MAT_FLAG_ELECTRIC : MAT_FLAG_NONE);
            def.gravityScale = (idx % 3 == 0) ? 0.25f : -0.35f;
            def.drag = 0.05f;
            def.restitution = 0.3f;
            def.spreadForce = 18.0f;
            def.collisionRadius = 1.0f;
            def.electricCharge = ((idx % 6 == 0) ? -0.75f : 0.0f);
            def.electricConductivity = ((idx % 6 == 0) ? 0.3f : 0.0f);
            def.texturePattern = TexturePattern::Plasma;
            def.baseColor = TextureRGBA{
                static_cast<std::uint8_t>(160 + ((u * 19u) % 90u)),
                static_cast<std::uint8_t>(170 + ((u * 23u) % 80u)),
                static_cast<std::uint8_t>(200 + ((u * 7u) % 55u)),
                255};
            def.accentColor = TextureRGBA{
                static_cast<std::uint8_t>(120 + ((u * 31u) % 100u)),
                static_cast<std::uint8_t>(140 + ((u * 17u) % 100u)),
                static_cast<std::uint8_t>(220 + ((u * 5u) % 35u)),
                255};
        } else {
            def.phase = MaterialPhase::Radioactive;
            def.flags = MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_RADIOACTIVE | MAT_FLAG_CAN_FALL;
            def.gravityScale = 0.8f;
            def.drag = 0.02f;
            def.decayRate = 0.25f;
            def.decayHeatRelease = 15.0f;
            def.decayToMaterial = static_cast<MaterialId>(20 + (idx % 30));
            def.collisionRadius = 1.2f;
            def.texturePattern = TexturePattern::Plasma;
            def.baseColor = TextureRGBA{130, 245, 55, 255};
            def.accentColor = TextureRGBA{225, 255, 90, 255};
        }

        def.textureSeed = 1000u + u * 97u;
        def.textureScale = 3.0f + static_cast<float>(idx % 6);

        if (setMaterial(id, def)) {
            ++registered;
        }
    }
    return registered;
}

bool MaterialTable::setMaterial(MaterialId id, const MaterialDef& def) noexcept {
    if (static_cast<std::size_t>(id) >= MAX_MATERIALS || !isValidDef(def)) {
        return false;
    }
    table_[id] = def;
    if (!custom_[id]) {
        custom_[id] = true;
        ++customCount_;
    }
    return true;
}

bool MaterialTable::setCanFall(MaterialId id, bool canFall) noexcept {
    if (static_cast<std::size_t>(id) >= MAX_MATERIALS) {
        return false;
    }
    if (!custom_[id]) {
        custom_[id] = true;
        ++customCount_;
    }
    if (canFall) {
        table_[id].flags = static_cast<MaterialFlags>(table_[id].flags | MAT_FLAG_CAN_FALL);
    } else {
        table_[id].flags = static_cast<MaterialFlags>(table_[id].flags & ~MAT_FLAG_CAN_FALL);
    }
    return true;
}

bool MaterialTable::isCanFall(MaterialId id) const noexcept {
    if (static_cast<std::size_t>(id) >= MAX_MATERIALS) {
        return false;
    }
    return (table_[id].flags & MAT_FLAG_CAN_FALL) != 0;
}

const MaterialDef& MaterialTable::getMaterial(MaterialId id) const noexcept {
    if (static_cast<std::size_t>(id) >= MAX_MATERIALS) {
        return table_[DEFAULT_MATERIAL_ID];
    }
    return table_[id];
}

bool MaterialTable::hasCustomMaterial(MaterialId id) const noexcept {
    if (static_cast<std::size_t>(id) >= MAX_MATERIALS) {
        return false;
    }
    return custom_[id];
}

std::size_t MaterialTable::customCount() const noexcept {
    return customCount_;
}

TextureRGBA MaterialTable::sampleTextureColor(MaterialId id, float worldX, float worldY) const noexcept {
    const MaterialDef& mat = getMaterial(id);
    const float scale = (mat.textureScale > 0.0f && std::isfinite(mat.textureScale)) ? mat.textureScale : 4.0f;
    const float sx = std::isfinite(worldX) ? (worldX / scale) : 0.0f;
    const float sy = std::isfinite(worldY) ? (worldY / scale) : 0.0f;
    const int ix = static_cast<int>(std::floor(sx));
    const int iy = static_cast<int>(std::floor(sy));
    const std::uint32_t h = hashCoord(ix, iy, mat.textureSeed);

    float mixT = 0.0f;
    switch (mat.texturePattern) {
        case TexturePattern::Solid:
            mixT = 0.0f;
            break;
        case TexturePattern::Speckle:
            mixT = ((h & 0xFFu) > 165u) ? 0.85f : 0.15f;
            break;
        case TexturePattern::Striped: {
            const int band = ((ix + iy) % 4 + 4) % 4;
            mixT = (band == 0) ? 0.8f : 0.1f;
            break;
        }
        case TexturePattern::Grid: {
            const int gx = ((ix % 3) + 3) % 3;
            const int gy = ((iy % 3) + 3) % 3;
            mixT = (gx == 0 || gy == 0) ? 0.75f : 0.1f;
            break;
        }
        case TexturePattern::Plasma: {
            const float wave = 0.5f + 0.5f * std::sin(sx * 1.3f + sy * 0.9f + static_cast<float>(mat.textureSeed % 17u));
            mixT = wave;
            break;
        }
        case TexturePattern::Foam:
            mixT = ((h % 5u) == 0u) ? 0.9f : 0.2f;
            break;
        default:
            mixT = 0.0f;
            break;
    }

    TextureRGBA out{};
    out.r = blendChannel(mat.baseColor.r, mat.accentColor.r, mixT);
    out.g = blendChannel(mat.baseColor.g, mat.accentColor.g, mixT);
    out.b = blendChannel(mat.baseColor.b, mat.accentColor.b, mixT);
    out.a = mat.baseColor.a;
    return out;
}

} // namespace rm::materials
