#pragma once

#include "materials/ElementTexture.hpp"
#include "materials/MaterialTable.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace rm::materials::elements {

enum class ElementCategory : std::uint8_t {
    Basic = 0,
    Solid = 1,
    Liquid = 2,
    Gas = 3,
    Energy = 4,
    Radioactive = 5,
    Chemical = 6,
    Subatomic = 7
};

struct ElementEntry {
    MaterialId id{DEFAULT_MATERIAL_ID};
    std::string name{};
    std::string symbol{};
    ElementCategory category{ElementCategory::Basic};
    std::uint16_t atomicNumber{0};
    MaterialDef definition{};
    ElementTextureData texture{};
};

// ธาตุแยกไฟล์หลักและอนุภาคนิวเคลียร์
ElementEntry createWaterElement(const std::string& textureDir = "assets/textures/elements");
ElementEntry createUraniumElement(const std::string& textureDir = "assets/textures/elements");
ElementEntry createPlutoniumElement(const std::string& textureDir = "assets/textures/elements");
ElementEntry createProtonElement(const std::string& textureDir = "assets/textures/elements");
ElementEntry createNeutronElement(const std::string& textureDir = "assets/textures/elements");

// หมวด Radioactive: ครบ 24 ธาตุกัมมันตรังสีและไอโซโทป
std::vector<ElementEntry> createRadioactiveElements(
    const std::string& textureDir = "assets/textures/elements");

// ชุดธาตุพื้นฐาน สสารอุตสาหกรรม และพลังงาน (36 ชนิด)
std::vector<ElementEntry> createCommonSandboxElements(
    const std::string& textureDir = "assets/textures/elements");

// หมวด Chemical: ครบทุกธาตุในตารางธาตุ 118 ธาตุ (Z=1 Hydrogen ถึง Z=118 Oganesson)
std::vector<ElementEntry> createPeriodicTableChemicalElements(
    const std::string& textureDir = "assets/textures/elements");

// สร้างรายการธาตุทั้งหมด (รวม 181 ธาตุ)
std::vector<ElementEntry> buildAllModularElements(
    const std::string& textureDir = "assets/textures/elements");

// ลงทะเบียนธาตุทั้งหมดเข้า MaterialTable
std::size_t registerAllModularElements(
    MaterialTable& table,
    const std::string& textureDir = "assets/textures/elements");

} // namespace rm::materials::elements
