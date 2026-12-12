#include "materials/elements/ElementRegistry.hpp"
#include <array>

namespace rm::materials::elements {

namespace {

struct RadioactiveSpec {
    MaterialId id;
    std::uint16_t z;
    const char* symbol;
    const char* name;
    MaterialPhase phase;
    float decayRate;
    float heatRelease;
    float meltTemp;
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
};

// 21 ไอโซโทปกัมมันตรังสีเพิ่มเติม (รวมกับ U-235 [136] และ Pu-239 [137] และ Rn-222 เป็น 24 ธาตุกัมมันตรังสี)
constexpr std::array<RadioactiveSpec, 22> kExtraRadioactive = {{
    {138, 92, "U-238",  "uranium_238",      MaterialPhase::Radioactive, 0.12f, 18.0f, 1405.0f,  46, 204,  64},
    {139, 94, "Pu-238", "plutonium_238",    MaterialPhase::Radioactive, 0.42f, 48.0f,  912.5f,   0, 229, 255},
    {140, 90, "Th-232", "thorium_232",      MaterialPhase::Radioactive, 0.14f, 20.0f, 2023.0f, 100, 221,  23},
    {141, 88, "Ra-226", "radium_226",       MaterialPhase::Radioactive, 0.30f, 34.0f,  973.0f,   0, 230, 118},
    {142, 84, "Po-210", "polonium_210",     MaterialPhase::Radioactive, 0.55f, 60.0f,  527.0f, 118, 255,   3},
    {143, 86, "Rn-222", "radon_222",        MaterialPhase::Gas,         0.45f, 28.0f,  202.0f, 132, 255, 255},
    {144, 55, "Cs-137", "cesium_137",       MaterialPhase::Radioactive, 0.32f, 32.0f,  301.5f,  24, 255, 255},
    {145, 38, "Sr-90",  "strontium_90",     MaterialPhase::Radioactive, 0.28f, 30.0f, 1050.0f, 255, 110,  64},
    {146, 53, "I-131",  "iodine_131",       MaterialPhase::Gas,         0.48f, 26.0f,  386.8f, 213,   0, 249},
    {147, 27, "Co-60",  "cobalt_60",        MaterialPhase::Radioactive, 0.36f, 40.0f, 1768.0f,  64, 196, 255},
    {148, 95, "Am-241", "americium_241",    MaterialPhase::Radioactive, 0.26f, 29.0f, 1449.0f, 179, 136, 255},
    {149, 98, "Cf-252", "californium_252",  MaterialPhase::Radioactive, 0.65f, 75.0f, 1173.0f, 255, 145,   0},
    {150,  1, "H-3",    "tritium",          MaterialPhase::Gas,         0.22f, 16.0f,   20.3f,   0, 255, 170},
    {320,  6, "C-14",   "carbon_14",        MaterialPhase::Radioactive, 0.10f, 12.0f, 3800.0f,  84, 110, 122},
    {321, 19, "K-40",   "potassium_40",     MaterialPhase::Radioactive, 0.11f, 14.0f,  336.5f, 174, 213, 129},
    {322, 43, "Tc-99m", "technetium_99m",   MaterialPhase::Radioactive, 0.40f, 25.0f, 2430.0f, 105, 240, 174},
    {323, 89, "Ac-227", "actinium_227",     MaterialPhase::Radioactive, 0.34f, 36.0f, 1323.0f,  29, 233, 182},
    {324, 91, "Pa-231", "protactinium_231", MaterialPhase::Radioactive, 0.24f, 27.0f, 1841.0f, 118, 255, 122},
    {325, 93, "Np-237", "neptunium_237",    MaterialPhase::Radioactive, 0.25f, 28.0f,  917.0f,  77, 208, 225},
    {326, 96, "Cm-244", "curium_244",       MaterialPhase::Radioactive, 0.46f, 52.0f, 1613.0f, 128, 222, 234},
    {327, 97, "Bk-249", "berkelium_249",    MaterialPhase::Radioactive, 0.44f, 46.0f, 1259.0f, 149, 117, 205},
    {328, 99, "Es-253", "einsteinium_253",  MaterialPhase::Radioactive, 0.58f, 68.0f, 1133.0f, 255, 171,  64}
}};

} // namespace

std::vector<ElementEntry> createRadioactiveElements(const std::string& textureDir) {
    std::vector<ElementEntry> list;
    list.reserve(24);

    list.push_back(createUraniumElement(textureDir));
    list.push_back(createPlutoniumElement(textureDir));

    for (const auto& spec : kExtraRadioactive) {
        ElementEntry e{};
        e.id = spec.id;
        e.name = spec.name;
        e.symbol = spec.symbol;
        e.category = ElementCategory::Radioactive;
        e.atomicNumber = spec.z;

        MaterialDef def{};
        def.phase = spec.phase;
        def.flags = MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_RADIOACTIVE | MAT_FLAG_CAN_FALL | MAT_FLAG_THERMAL_CONDUCTIVE;
        def.gravityScale = (spec.phase == MaterialPhase::Gas) ? -0.25f : 1.15f;
        def.drag = 0.03f;
        def.restitution = 0.0f;
        def.conductivity = 0.65f;
        def.ambientCooling = 0.02f;
        def.spreadForce = (spec.phase == MaterialPhase::Gas) ? 18.0f : 2.0f;
        def.collisionRadius = 0.52f;
        def.meltTemperature = spec.meltTemp;
        def.decayRate = spec.decayRate * 0.03f;
        def.decayToMaterial = 282;
        def.decayHeatRelease = spec.heatRelease;
        def.texturePattern = (spec.phase == MaterialPhase::Gas) ? TexturePattern::Plasma : TexturePattern::Speckle;
        def.textureScale = 4.0f;
        def.textureSeed = static_cast<std::uint32_t>(spec.id) * 19u + 5u;
        def.baseColor = TextureRGBA{spec.r, spec.g, spec.b, 255};
        def.accentColor = TextureRGBA{
            static_cast<std::uint8_t>(spec.r < 215u ? spec.r + 40u : 255u),
            static_cast<std::uint8_t>(spec.g < 215u ? spec.g + 40u : 255u),
            static_cast<std::uint8_t>(spec.b < 215u ? spec.b + 40u : 255u),
            255
        };

        e.definition = def;
        e.texture = loadElementTextureFromFolder(e.name, textureDir);
        list.push_back(std::move(e));
    }

    return list;
}

} // namespace rm::materials::elements
