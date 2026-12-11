#pragma once

#include <cstddef>
#include <cstdint>

namespace rm::core {

struct EngineVersion {
    std::uint32_t major;
    std::uint32_t minor;
    std::uint32_t patch;
};

struct SimpleApkBuildInfo {
    const char* packageName{"com.realmatter.v2"};
    const char* versionName{"2.0.0"};
    std::uint32_t versionCode{200u};
    bool simpleTestMode{true};
    bool fullGameAndGuiAtV5{true};
};

EngineVersion getEngineVersion() noexcept;
const char* getEngineVersionString() noexcept;
SimpleApkBuildInfo getSimpleApkBuildInfo() noexcept;
std::size_t formatReleaseTag(char* outBuf, std::size_t bufSize) noexcept;

} // namespace rm::core
