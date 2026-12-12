#pragma once

#include "materials/ElementTexture.hpp"
#include "materials/MaterialTable.hpp"
#include <cstddef>
#include <string>

namespace rm::materials::elements {

struct ElementEntry {
    MaterialId id{DEFAULT_MATERIAL_ID};
    std::string name{};
    MaterialDef definition{};
    ElementTextureData texture{};
};

// ฟังก์ชันสร้างนิยามของแต่ละธาตุ (แยกไฟล์ .cpp รายตัว)
ElementEntry createWaterElement(const std::string& textureDir = "assets/textures/elements");
ElementEntry createUraniumElement(const std::string& textureDir = "assets/textures/elements");
ElementEntry createPlutoniumElement(const std::string& textureDir = "assets/textures/elements");

// ลงทะเบียนธาตุแยกไฟล์ทั้งหมดเข้า MaterialTable
std::size_t registerAllModularElements(
    MaterialTable& table,
    const std::string& textureDir = "assets/textures/elements");

} // namespace rm::materials::elements
