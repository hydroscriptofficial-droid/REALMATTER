#include "core/Version.hpp"
#include <cstdio>

namespace rm::core {

EngineVersion getEngineVersion() noexcept {
    return EngineVersion{2, 0, 0};
}

const char* getEngineVersionString() noexcept {
    return "2.0.0";
}

SimpleApkBuildInfo getSimpleApkBuildInfo() noexcept {
    return SimpleApkBuildInfo{
        "com.realmatter.v2",
        "2.0.0",
        200u,
        true,
        true};
}

std::size_t formatReleaseTag(char* outBuf, std::size_t bufSize) noexcept {
    if (outBuf == nullptr || bufSize == 0) {
        return 0;
    }
    const int written = std::snprintf(outBuf, bufSize, "v%s-github-apk", getEngineVersionString());
    if (written <= 0) {
        outBuf[0] = '\0';
        return 0;
    }
    const std::size_t uWritten = static_cast<std::size_t>(written);
    return (uWritten < bufSize) ? uWritten : (bufSize - 1);
}

} // namespace rm::core
