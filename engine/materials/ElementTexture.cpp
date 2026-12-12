#include "materials/ElementTexture.hpp"
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace rm::materials {

namespace {

bool parseHexRGBA(const std::string& token, TextureRGBA& out) noexcept {
    std::string s = token;
    if (!s.empty() && s[0] == '#') {
        s.erase(0, 1);
    }
    if (s.size() != 6 && s.size() != 8) {
        return false;
    }
    char* endPtr = nullptr;
    const unsigned long val = std::strtoul(s.c_str(), &endPtr, 16);
    if (endPtr == nullptr || *endPtr != '\0') {
        return false;
    }
    if (s.size() == 8) {
        out.r = static_cast<std::uint8_t>((val >> 24) & 0xFFul);
        out.g = static_cast<std::uint8_t>((val >> 16) & 0xFFul);
        out.b = static_cast<std::uint8_t>((val >> 8) & 0xFFul);
        out.a = static_cast<std::uint8_t>(val & 0xFFul);
    } else {
        out.r = static_cast<std::uint8_t>((val >> 16) & 0xFFul);
        out.g = static_cast<std::uint8_t>((val >> 8) & 0xFFul);
        out.b = static_cast<std::uint8_t>(val & 0xFFul);
        out.a = 255u;
    }
    return true;
}

std::uint32_t positiveMod(int v, std::uint32_t m) noexcept {
    const int mod = static_cast<int>(m);
    int r = v % mod;
    if (r < 0) {
        r += mod;
    }
    return static_cast<std::uint32_t>(r);
}

} // namespace

TextureRGBA ElementTextureData::sample(float worldX, float worldY) const noexcept {
    if (!isValid()) {
        return TextureRGBA{255, 0, 255, 255};
    }
    const int ix = static_cast<int>(std::floor(worldX));
    const int iy = static_cast<int>(std::floor(worldY));
    const std::uint32_t tx = positiveMod(ix, width);
    const std::uint32_t ty = positiveMod(iy, height);
    const std::size_t index = static_cast<std::size_t>(ty) * static_cast<std::size_t>(width) +
                              static_cast<std::size_t>(tx);
    return pixels[index];
}

ElementTextureData parseElementTextureText(const std::string& content) {
    ElementTextureData data{};
    std::istringstream stream(content);
    std::string magic;
    std::uint32_t w = 0;
    std::uint32_t h = 0;
    if (!(stream >> magic >> w >> h) || magic != "RMTEX1" || w == 0u || h == 0u || w > 512u || h > 512u) {
        return ElementTextureData{};
    }

    const std::size_t total = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
    data.width = w;
    data.height = h;
    data.pixels.reserve(total);

    std::string token;
    while (data.pixels.size() < total && (stream >> token)) {
        TextureRGBA px{};
        if (!parseHexRGBA(token, px)) {
            return ElementTextureData{};
        }
        data.pixels.push_back(px);
    }

    if (!data.isValid()) {
        return ElementTextureData{};
    }
    return data;
}

ElementTextureData loadElementTextureFromFolder(
    const std::string& elementName,
    const std::string& baseDir) {
    if (elementName.empty()) {
        return ElementTextureData{};
    }

    const std::string paths[2] = {
        baseDir + "/" + elementName + ".rmtex",
        "../" + baseDir + "/" + elementName + ".rmtex"
    };

    std::ifstream file;
    for (const auto& path : paths) {
        file.open(path);
        if (file.is_open()) {
            break;
        }
        file.clear();
    }

    if (!file.is_open()) {
        return ElementTextureData{};
    }

    std::ostringstream ss;
    ss << file.rdbuf();
    return parseElementTextureText(ss.str());
}

TextureRGBA resolveElementPixelColor(
    const MaterialTable& table,
    MaterialId id,
    const ElementTextureData* customTexture,
    float worldX,
    float worldY) noexcept {
    if (customTexture != nullptr && customTexture->isValid()) {
        return customTexture->sample(worldX, worldY);
    }
    return table.sampleTextureColor(id, worldX, worldY);
}

} // namespace rm::materials
