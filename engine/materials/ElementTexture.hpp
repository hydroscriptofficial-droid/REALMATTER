#pragma once

#include "materials/MaterialTable.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace rm::materials {

struct ElementTextureData {
    std::uint32_t width{0};
    std::uint32_t height{0};
    std::vector<TextureRGBA> pixels{};

    [[nodiscard]] bool isValid() const noexcept {
        return width > 0u && height > 0u &&
               pixels.size() == static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    }

    [[nodiscard]] TextureRGBA sample(float worldX, float worldY) const noexcept;
};

[[nodiscard]] ElementTextureData parseElementTextureText(const std::string& content);

[[nodiscard]] ElementTextureData loadElementTextureFromFolder(
    const std::string& elementName,
    const std::string& baseDir = "assets/textures/elements");

[[nodiscard]] TextureRGBA resolveElementPixelColor(
    const MaterialTable& table,
    MaterialId id,
    const ElementTextureData* customTexture,
    float worldX,
    float worldY) noexcept;

} // namespace rm::materials
