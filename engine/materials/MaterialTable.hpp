#pragma once

#include <cstddef>
#include <cstdint>

namespace rm::materials {

using MaterialId = std::uint16_t;
using MaterialFlags = std::uint16_t;

constexpr std::size_t MAX_MATERIALS = 512;
constexpr MaterialId DEFAULT_MATERIAL_ID = 0;
constexpr std::size_t ELEMENT_CATALOG_COUNT = 150;

enum class MaterialPhase : std::uint8_t {
    Solid = 0,
    Liquid = 1,
    Gas = 2,
    Radioactive = 3,
    Wall = 4
};

enum class TexturePattern : std::uint8_t {
    Solid = 0,
    Speckle = 1,
    Striped = 2,
    Grid = 3,
    Plasma = 4,
    Foam = 5
};

struct TextureRGBA {
    std::uint8_t r{180};
    std::uint8_t g{180};
    std::uint8_t b{180};
    std::uint8_t a{255};
};

enum MaterialFlagBits : MaterialFlags {
    MAT_FLAG_NONE = 0u,
    MAT_FLAG_STATIC = 1u << 0,
    MAT_FLAG_THERMAL_CONDUCTIVE = 1u << 1,
    MAT_FLAG_AMBIENT_COOLING = 1u << 2,
    MAT_FLAG_MELTABLE = 1u << 3,
    MAT_FLAG_FREEZABLE = 1u << 4,
    MAT_FLAG_RADIOACTIVE = 1u << 5,
    MAT_FLAG_WALL = 1u << 6,
    MAT_FLAG_ELECTRIC = 1u << 7,
    MAT_FLAG_CAN_FALL = 1u << 8
};

struct MaterialDef {
    float gravityScale{1.0f};
    float drag{0.0f};
    float restitution{0.0f};
    float conductivity{0.0f};
    float ambientCooling{0.0f};
    float defaultMaxLife{0.0f};
    float collisionRadius{1.0f};
    float meltTemperature{0.0f};
    float freezeTemperature{0.0f};
    float latentHeatMelt{0.0f};
    float latentHeatFreeze{0.0f};
    float decayRate{0.0f};
    float decayHeatRelease{0.0f};
    float spreadForce{0.0f};
    float electricCharge{0.0f};
    float electricConductivity{0.0f};
    float textureScale{4.0f};
    std::uint32_t textureSeed{1u};
    MaterialId meltToMaterial{DEFAULT_MATERIAL_ID};
    MaterialId freezeToMaterial{DEFAULT_MATERIAL_ID};
    MaterialId decayToMaterial{DEFAULT_MATERIAL_ID};
    MaterialPhase phase{MaterialPhase::Solid};
    TexturePattern texturePattern{TexturePattern::Solid};
    MaterialFlags flags{MAT_FLAG_AMBIENT_COOLING};
    TextureRGBA baseColor{170, 175, 185, 255};
    TextureRGBA accentColor{110, 118, 130, 255};
};

class MaterialTable {
public:
    MaterialTable() noexcept;

    void resetDefaults() noexcept;
    std::size_t populateStandard150Elements() noexcept;

    bool setMaterial(MaterialId id, const MaterialDef& def) noexcept;
    bool setCanFall(MaterialId id, bool canFall) noexcept;
    bool isCanFall(MaterialId id) const noexcept;

    const MaterialDef& getMaterial(MaterialId id) const noexcept;
    bool hasCustomMaterial(MaterialId id) const noexcept;
    std::size_t customCount() const noexcept;

    TextureRGBA sampleTextureColor(MaterialId id, float worldX, float worldY) const noexcept;

private:
    static bool isValidDef(const MaterialDef& def) noexcept;
    static MaterialDef defaultMaterialDef() noexcept;

    MaterialDef table_[MAX_MATERIALS]{};
    bool custom_[MAX_MATERIALS]{};
    std::size_t customCount_{0};
};

} // namespace rm::materials
