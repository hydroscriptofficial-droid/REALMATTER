#include "materials/elements/ElementRegistry.hpp"
#include <array>

namespace rm::materials::elements {

namespace {

struct PeriodicSpec {
    std::uint16_t z;
    const char* symbol;
    const char* name;
    MaterialPhase phase;
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
    bool radioactive;
    bool conductive;
};

constexpr std::array<PeriodicSpec, 118> kPeriodicTable = {{
    {1,   "H",  "hydrogen",      MaterialPhase::Gas,         200, 235, 255, false, false},
    {2,   "He", "helium",        MaterialPhase::Gas,         255, 218, 225, false, false},
    {3,   "Li", "lithium",       MaterialPhase::Solid,       204, 198, 210, false, true},
    {4,   "Be", "beryllium",     MaterialPhase::Solid,       165, 190, 175, false, true},
    {5,   "B",  "boron",         MaterialPhase::Solid,       140, 130, 125, false, false},
    {6,   "C",  "carbon",        MaterialPhase::Solid,        52,  54,  58, false, true},
    {7,   "N",  "nitrogen",      MaterialPhase::Gas,         175, 205, 255, false, false},
    {8,   "O",  "oxygen",        MaterialPhase::Gas,         135, 206, 250, false, false},
    {9,   "F",  "fluorine",      MaterialPhase::Gas,         195, 255, 145, false, false},
    {10,  "Ne", "neon",          MaterialPhase::Gas,         255,  85,  85, false, true},
    {11,  "Na", "sodium",        MaterialPhase::Solid,       212, 216, 224, false, true},
    {12,  "Mg", "magnesium",     MaterialPhase::Solid,       225, 228, 232, false, true},
    {13,  "Al", "aluminum",      MaterialPhase::Solid,       195, 202, 210, false, true},
    {14,  "Si", "silicon",       MaterialPhase::Solid,       115, 124, 140, false, true},
    {15,  "P",  "phosphorus",    MaterialPhase::Solid,       225,  95,  65, false, false},
    {16,  "S",  "sulfur",        MaterialPhase::Solid,       245, 230,  66, false, false},
    {17,  "Cl", "chlorine",      MaterialPhase::Gas,         168, 235,  85, false, false},
    {18,  "Ar", "argon",         MaterialPhase::Gas,         185, 155, 245, false, false},
    {19,  "K",  "potassium",     MaterialPhase::Solid,       198, 192, 212, false, true},
    {20,  "Ca", "calcium",       MaterialPhase::Solid,       228, 226, 220, false, true},
    {21,  "Sc", "scandium",      MaterialPhase::Solid,       188, 194, 200, false, true},
    {22,  "Ti", "titanium",      MaterialPhase::Solid,       172, 178, 188, false, true},
    {23,  "V",  "vanadium",      MaterialPhase::Solid,       158, 165, 176, false, true},
    {24,  "Cr", "chromium",      MaterialPhase::Solid,       205, 212, 220, false, true},
    {25,  "Mn", "manganese",     MaterialPhase::Solid,       168, 158, 172, false, true},
    {26,  "Fe", "iron",          MaterialPhase::Solid,       152, 156, 162, false, true},
    {27,  "Co", "cobalt",        MaterialPhase::Solid,       110, 142, 198, false, true},
    {28,  "Ni", "nickel",        MaterialPhase::Solid,       182, 188, 182, false, true},
    {29,  "Cu", "copper",        MaterialPhase::Solid,       218, 125,  72, false, true},
    {30,  "Zn", "zinc",          MaterialPhase::Solid,       176, 186, 196, false, true},
    {31,  "Ga", "gallium",       MaterialPhase::Liquid,      190, 204, 216, false, true},
    {32,  "Ge", "germanium",     MaterialPhase::Solid,       142, 150, 158, false, true},
    {33,  "As", "arsenic",       MaterialPhase::Solid,       128, 136, 128, false, false},
    {34,  "Se", "selenium",      MaterialPhase::Solid,       165, 112, 112, false, false},
    {35,  "Br", "bromine",       MaterialPhase::Liquid,      168,  48,  32, false, false},
    {36,  "Kr", "krypton",       MaterialPhase::Gas,         205, 225, 245, false, false},
    {37,  "Rb", "rubidium",      MaterialPhase::Solid,       192, 175, 185, false, true},
    {38,  "Sr", "strontium",     MaterialPhase::Solid,       215, 210, 192, false, true},
    {39,  "Y",  "yttrium",       MaterialPhase::Solid,       182, 192, 192, false, true},
    {40,  "Zr", "zirconium",     MaterialPhase::Solid,       178, 186, 192, false, true},
    {41,  "Nb", "niobium",       MaterialPhase::Solid,       162, 174, 184, false, true},
    {42,  "Mo", "molybdenum",    MaterialPhase::Solid,       150, 162, 174, false, true},
    {43,  "Tc", "technetium",    MaterialPhase::Radioactive, 145, 215, 165, true,  true},
    {44,  "Ru", "ruthenium",     MaterialPhase::Solid,       158, 166, 172, false, true},
    {45,  "Rh", "rhodium",       MaterialPhase::Solid,       210, 216, 222, false, true},
    {46,  "Pd", "palladium",     MaterialPhase::Solid,       198, 202, 206, false, true},
    {47,  "Ag", "silver",        MaterialPhase::Solid,       228, 232, 238, false, true},
    {48,  "Cd", "cadmium",       MaterialPhase::Solid,       186, 182, 168, false, true},
    {49,  "In", "indium",        MaterialPhase::Solid,       172, 180, 196, false, true},
    {50,  "Sn", "tin",           MaterialPhase::Solid,       188, 194, 198, false, true},
    {51,  "Sb", "antimony",      MaterialPhase::Solid,       162, 168, 178, false, false},
    {52,  "Te", "tellurium",     MaterialPhase::Solid,       155, 152, 142, false, false},
    {53,  "I",  "iodine",        MaterialPhase::Solid,       118,  62, 148, false, false},
    {54,  "Xe", "xenon",         MaterialPhase::Gas,         145, 185, 255, false, true},
    {55,  "Cs", "cesium",        MaterialPhase::Liquid,      225, 202, 135, false, true},
    {56,  "Ba", "barium",        MaterialPhase::Solid,       195, 205, 185, false, true},
    {57,  "La", "lanthanum",     MaterialPhase::Solid,       182, 194, 202, false, true},
    {58,  "Ce", "cerium",        MaterialPhase::Solid,       192, 196, 188, false, true},
    {59,  "Pr", "praseodymium",  MaterialPhase::Solid,       178, 204, 182, false, true},
    {60,  "Nd", "neodymium",     MaterialPhase::Solid,       186, 182, 204, false, true},
    {61,  "Pm", "promethium",    MaterialPhase::Radioactive, 130, 235, 165, true,  true},
    {62,  "Sm", "samarium",      MaterialPhase::Solid,       184, 190, 196, false, true},
    {63,  "Eu", "europium",      MaterialPhase::Solid,       196, 186, 198, false, true},
    {64,  "Gd", "gadolinium",    MaterialPhase::Solid,       182, 190, 198, false, true},
    {65,  "Tb", "terbium",       MaterialPhase::Solid,       178, 188, 186, false, true},
    {66,  "Dy", "dysprosium",    MaterialPhase::Solid,       174, 184, 192, false, true},
    {67,  "Ho", "holmium",       MaterialPhase::Solid,       176, 186, 190, false, true},
    {68,  "Er", "erbium",        MaterialPhase::Solid,       188, 178, 188, false, true},
    {69,  "Tm", "thulium",       MaterialPhase::Solid,       174, 184, 188, false, true},
    {70,  "Yb", "ytterbium",     MaterialPhase::Solid,       180, 188, 182, false, true},
    {71,  "Lu", "lutetium",      MaterialPhase::Solid,       176, 186, 194, false, true},
    {72,  "Hf", "hafnium",       MaterialPhase::Solid,       166, 176, 186, false, true},
    {73,  "Ta", "tantalum",      MaterialPhase::Solid,       148, 158, 172, false, true},
    {74,  "W",  "tungsten",      MaterialPhase::Solid,       126, 134, 146, false, true},
    {75,  "Re", "rhenium",       MaterialPhase::Solid,       164, 172, 180, false, true},
    {76,  "Os", "osmium",        MaterialPhase::Solid,       128, 144, 168, false, true},
    {77,  "Ir", "iridium",       MaterialPhase::Solid,       196, 202, 210, false, true},
    {78,  "Pt", "platinum",      MaterialPhase::Solid,       218, 222, 228, false, true},
    {79,  "Au", "gold",          MaterialPhase::Solid,       255, 215,   0, false, true},
    {80,  "Hg", "mercury",       MaterialPhase::Liquid,      192, 198, 206, false, true},
    {81,  "Tl", "thallium",      MaterialPhase::Solid,       162, 168, 176, false, true},
    {82,  "Pb", "lead",          MaterialPhase::Solid,       102, 108, 118, false, true},
    {83,  "Bi", "bismuth",       MaterialPhase::Solid,       188, 162, 198, false, true},
    {84,  "Po", "polonium",      MaterialPhase::Radioactive, 115, 240, 125, true,  true},
    {85,  "At", "astatine",      MaterialPhase::Radioactive, 125, 195, 145, true,  false},
    {86,  "Rn", "radon",         MaterialPhase::Radioactive, 140, 255, 180, true,  false},
    {87,  "Fr", "francium",      MaterialPhase::Radioactive, 155, 235, 140, true,  true},
    {88,  "Ra", "radium",        MaterialPhase::Radioactive, 100, 255, 135, true,  true},
    {89,  "Ac", "actinium",      MaterialPhase::Radioactive, 120, 230, 175, true,  true},
    {90,  "Th", "thorium",       MaterialPhase::Radioactive, 145, 215, 155, true,  true},
    {91,  "Pa", "protactinium",  MaterialPhase::Radioactive, 135, 225, 160, true,  true},
    {92,  "U",  "uranium_chem",  MaterialPhase::Radioactive,  75, 245,  55, true,  true},
    {93,  "Np", "neptunium",     MaterialPhase::Radioactive,  95, 230, 145, true,  true},
    {94,  "Pu", "plutonium_chem",MaterialPhase::Radioactive,  45, 235, 245, true,  true},
    {95,  "Am", "americium",     MaterialPhase::Radioactive, 120, 240, 190, true,  true},
    {96,  "Cm", "curium",        MaterialPhase::Radioactive, 135, 220, 215, true,  true},
    {97,  "Bk", "berkelium",     MaterialPhase::Radioactive, 145, 210, 210, true,  true},
    {98,  "Cf", "californium",   MaterialPhase::Radioactive, 155, 225, 195, true,  true},
    {99,  "Es", "einsteinium",   MaterialPhase::Radioactive, 165, 215, 225, true,  true},
    {100, "Fm", "fermium",       MaterialPhase::Radioactive, 150, 205, 220, true,  true},
    {101, "Md", "mendelevium",   MaterialPhase::Radioactive, 145, 195, 215, true,  true},
    {102, "No", "nobelium",      MaterialPhase::Radioactive, 140, 190, 210, true,  true},
    {103, "Lr", "lawrencium",    MaterialPhase::Radioactive, 135, 185, 205, true,  true},
    {104, "Rf", "rutherfordium", MaterialPhase::Radioactive, 155, 195, 185, true,  true},
    {105, "Db", "dubnium",       MaterialPhase::Radioactive, 150, 190, 180, true,  true},
    {106, "Sg", "seaborgium",    MaterialPhase::Radioactive, 145, 185, 175, true,  true},
    {107, "Bh", "bohrium",       MaterialPhase::Radioactive, 140, 180, 170, true,  true},
    {108, "Hs", "hassium",       MaterialPhase::Radioactive, 135, 175, 165, true,  true},
    {109, "Mt", "meitnerium",    MaterialPhase::Radioactive, 130, 170, 160, true,  true},
    {110, "Ds", "darmstadtium",  MaterialPhase::Radioactive, 135, 175, 175, true,  true},
    {111, "Rg", "roentgenium",   MaterialPhase::Radioactive, 165, 185, 155, true,  true},
    {112, "Cn", "copernicium",   MaterialPhase::Radioactive, 155, 180, 185, true,  true},
    {113, "Nh", "nihonium",      MaterialPhase::Radioactive, 150, 175, 180, true,  true},
    {114, "Fl", "flerovium",     MaterialPhase::Radioactive, 145, 170, 175, true,  true},
    {115, "Mc", "moscovium",     MaterialPhase::Radioactive, 140, 165, 170, true,  true},
    {116, "Lv", "livermorium",   MaterialPhase::Radioactive, 135, 160, 165, true,  true},
    {117, "Ts", "tennessine",    MaterialPhase::Radioactive, 130, 155, 160, true,  false},
    {118, "Og", "oganesson",     MaterialPhase::Radioactive, 165, 145, 215, true,  false}
}};

} // namespace

std::vector<ElementEntry> createPeriodicTableChemicalElements(const std::string& textureDir) {
    std::vector<ElementEntry> entries;
    entries.reserve(kPeriodicTable.size());

    for (const auto& spec : kPeriodicTable) {
        ElementEntry e{};
        e.id = static_cast<MaterialId>(200u + spec.z); // IDs 201..318
        e.name = spec.name;
        e.symbol = spec.symbol;
        e.category = ElementCategory::Chemical;
        e.atomicNumber = spec.z;

        MaterialDef def{};
        def.phase = spec.phase;
        def.flags = MAT_FLAG_AMBIENT_COOLING | MAT_FLAG_CAN_FALL;
        if (spec.conductive) {
            def.flags |= MAT_FLAG_THERMAL_CONDUCTIVE | MAT_FLAG_ELECTRIC;
            def.conductivity = 0.6f;
            def.electricConductivity = 0.75f;
        }
        if (spec.radioactive) {
            def.flags |= MAT_FLAG_RADIOACTIVE;
            def.decayRate = 0.2f;
            def.decayHeatRelease = 18.0f;
        }

        if (spec.phase == MaterialPhase::Gas) {
            def.gravityScale = (spec.z <= 10u) ? -0.35f : 0.15f;
            def.drag = 0.04f;
            def.spreadForce = 18.0f;
            def.texturePattern = TexturePattern::Plasma;
        } else if (spec.phase == MaterialPhase::Liquid) {
            def.gravityScale = 0.95f;
            def.drag = 0.03f;
            def.spreadForce = 13.0f;
            def.texturePattern = TexturePattern::Foam;
        } else if (spec.phase == MaterialPhase::Radioactive) {
            def.gravityScale = 1.1f;
            def.drag = 0.02f;
            def.spreadForce = 2.0f;
            def.texturePattern = TexturePattern::Speckle;
        } else {
            def.gravityScale = 1.05f;
            def.drag = 0.02f;
            def.spreadForce = 1.5f;
            def.texturePattern = TexturePattern::Speckle;
        }

        def.collisionRadius = 0.52f;
        def.textureScale = 4.0f;
        def.textureSeed = static_cast<std::uint32_t>(spec.z) * 97u + 13u;
        def.baseColor = TextureRGBA{spec.r, spec.g, spec.b, 255};
        def.accentColor = TextureRGBA{
            static_cast<std::uint8_t>(spec.r > 30u ? spec.r - 30u : 0u),
            static_cast<std::uint8_t>(spec.g > 30u ? spec.g - 30u : 0u),
            static_cast<std::uint8_t>(spec.b > 30u ? spec.b - 30u : 0u),
            255
        };

        e.definition = def;
        e.texture = loadElementTextureFromFolder(e.name, textureDir);
        entries.push_back(std::move(e));
    }

    return entries;
}

std::vector<ElementEntry> buildAllModularElements(const std::string& textureDir) {
    std::vector<ElementEntry> all;
    all.reserve(185);

    all.push_back(createWaterElement(textureDir));
    all.push_back(createProtonElement(textureDir));
    all.push_back(createNeutronElement(textureDir));

    auto rads = createRadioactiveElements(textureDir);
    for (auto& r : rads) {
        all.push_back(std::move(r));
    }

    auto common = createCommonSandboxElements(textureDir);
    for (auto& c : common) {
        all.push_back(std::move(c));
    }

    auto chemicals = createPeriodicTableChemicalElements(textureDir);
    for (auto& ch : chemicals) {
        all.push_back(std::move(ch));
    }

    return all;
}

std::size_t registerAllModularElements(
    MaterialTable& table,
    const std::string& textureDir) {
    const auto all = buildAllModularElements(textureDir);
    std::size_t count = 0;
    for (const auto& e : all) {
        if (table.setMaterial(e.id, e.definition)) {
            ++count;
        }
    }
    return count;
}

} // namespace rm::materials::elements
