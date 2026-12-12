#include <jni.h>
#include "materials/ElementTexture.hpp"
#include "materials/elements/ElementRegistry.hpp"
#include "simulation/SimulationWorld.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace {

struct EngineContext {
    rm::simulation::SimulationWorld world{};
    std::vector<rm::materials::elements::ElementEntry> catalog{};
    std::unordered_map<rm::materials::MaterialId, std::size_t> idToIndex{};
    int width{160};
    int height{240};
    bool ready{false};
};

EngineContext& ctx() {
    static EngineContext instance;
    return instance;
}

void ensureInitialized(int width, int height) {
    auto& c = ctx();
    c.width = std::max(64, width);
    c.height = std::max(64, height);

    rm::simulation::WorldConfig cfg{};
    cfg.width = static_cast<float>(c.width);
    cfg.height = static_cast<float>(c.height);
    cfg.cellSize = 4.0f;
    cfg.maxCellCapacity = 64;
    cfg.gravityY = 98.0f;
    cfg.maxParticles = 8192;
    cfg.payloadBudgetBytes = 8192u * rm::particles::ParticlePool::bytesPerSlot();
    cfg.boundsMode = rm::simulation::WorldBoundsMode::ClampBounce;

    c.world.initialize(cfg);
    c.catalog = rm::materials::elements::buildAllModularElements("assets/textures/elements");
    c.idToIndex.clear();
    for (std::size_t i = 0; i < c.catalog.size(); ++i) {
        c.world.registerMaterial(c.catalog[i].id, c.catalog[i].definition);
        c.idToIndex[c.catalog[i].id] = i;
    }
    c.ready = true;
}

} // namespace

extern "C" {

JNIEXPORT void JNICALL
Java_com_realmatter_v2_NativeEngine_nativeInit(JNIEnv*, jclass, jint width, jint height) {
    ensureInitialized(static_cast<int>(width), static_cast<int>(height));
}

JNIEXPORT void JNICALL
Java_com_realmatter_v2_NativeEngine_nativeStep(JNIEnv*, jclass, jfloat dt) {
    auto& c = ctx();
    if (!c.ready) {
        ensureInitialized(c.width, c.height);
    }
    const double clampedDt = std::clamp(static_cast<double>(dt), 0.001, 0.05);
    c.world.update(clampedDt);
}

JNIEXPORT void JNICALL
Java_com_realmatter_v2_NativeEngine_nativeClear(JNIEnv*, jclass) {
    auto& c = ctx();
    if (c.ready) {
        c.world.clearParticles();
    }
}

JNIEXPORT void JNICALL
Java_com_realmatter_v2_NativeEngine_nativeSpawnBrush(
    JNIEnv*, jclass, jint materialId, jfloat x, jfloat y, jint radius) {
    auto& c = ctx();
    if (!c.ready) {
        return;
    }
    const auto matId = static_cast<rm::materials::MaterialId>(materialId);
    const auto& matDef = c.world.materials().getMaterial(matId);
    const int r = std::clamp(static_cast<int>(radius), 1, 12);

    for (int dy = -r; dy <= r; ++dy) {
        for (int dx = -r; dx <= r; ++dx) {
            if (dx * dx + dy * dy > r * r) {
                continue;
            }
            const float px = static_cast<float>(x) + static_cast<float>(dx) * 1.5f;
            const float py = static_cast<float>(y) + static_cast<float>(dy) * 1.5f;
            if (px < 1.0f || py < 1.0f || px >= static_cast<float>(c.width - 1) || py >= static_cast<float>(c.height - 1)) {
                continue;
            }
            rm::particles::ParticleSlot slot{};
            slot.x = px;
            slot.y = py;
            slot.mass = 1.0f;
            slot.temperature = 293.15f;
            slot.maxLife = matDef.defaultMaxLife;
            slot.material = matId;
            slot.active = 1;
            (void)c.world.spawnParticle(slot, nullptr);
        }
    }
}

JNIEXPORT jint JNICALL
Java_com_realmatter_v2_NativeEngine_nativeGetActiveCount(JNIEnv*, jclass) {
    auto& c = ctx();
    if (!c.ready) {
        return 0;
    }
    return static_cast<jint>(c.world.pool().activeCount());
}

JNIEXPORT jint JNICALL
Java_com_realmatter_v2_NativeEngine_nativeGetElementCount(JNIEnv*, jclass) {
    auto& c = ctx();
    if (!c.ready) {
        ensureInitialized(c.width, c.height);
    }
    return static_cast<jint>(c.catalog.size());
}

JNIEXPORT jint JNICALL
Java_com_realmatter_v2_NativeEngine_nativeGetElementId(JNIEnv*, jclass, jint index) {
    auto& c = ctx();
    const auto idx = static_cast<std::size_t>(index);
    if (idx >= c.catalog.size()) {
        return 0;
    }
    return static_cast<jint>(c.catalog[idx].id);
}

JNIEXPORT jint JNICALL
Java_com_realmatter_v2_NativeEngine_nativeGetElementCategory(JNIEnv*, jclass, jint index) {
    auto& c = ctx();
    const auto idx = static_cast<std::size_t>(index);
    if (idx >= c.catalog.size()) {
        return 0;
    }
    return static_cast<jint>(c.catalog[idx].category);
}

JNIEXPORT jstring JNICALL
Java_com_realmatter_v2_NativeEngine_nativeGetElementLabel(JNIEnv* env, jclass, jint index) {
    auto& c = ctx();
    const auto idx = static_cast<std::size_t>(index);
    if (idx >= c.catalog.size()) {
        return env->NewStringUTF("?");
    }
    const auto& e = c.catalog[idx];
    std::string label;
    if (e.atomicNumber > 0) {
        label = std::to_string(e.atomicNumber) + ":" + e.symbol + " (" + e.name + ")";
    } else {
        label = e.symbol + " (" + e.name + ")";
    }
    return env->NewStringUTF(label.c_str());
}

JNIEXPORT void JNICALL
Java_com_realmatter_v2_NativeEngine_nativeRenderPixels(JNIEnv* env, jclass, jintArray outPixels) {
    auto& c = ctx();
    if (!c.ready || outPixels == nullptr) {
        return;
    }
    const jsize len = env->GetArrayLength(outPixels);
    const std::size_t totalPixels = static_cast<std::size_t>(c.width) * static_cast<std::size_t>(c.height);
    if (static_cast<std::size_t>(len) < totalPixels) {
        return;
    }

    jint* buf = env->GetIntArrayElements(outPixels, nullptr);
    if (buf == nullptr) {
        return;
    }

    // พื้นหลังสีเข้ม
    const jint bg = static_cast<jint>(0xFF10131Au);
    std::fill(buf, buf + totalPixels, bg);

    const std::size_t cap = c.world.pool().capacity();
    for (std::size_t i = 0; i < cap; ++i) {
        const auto* p = c.world.pool().get(static_cast<rm::particles::SlotIndex>(i));
        if (p == nullptr || p->active == 0) {
            continue;
        }
        const int px = static_cast<int>(std::floor(p->x));
        const int py = static_cast<int>(std::floor(p->y));
        if (px < 0 || py < 0 || px >= c.width || py >= c.height) {
            continue;
        }

        const rm::materials::ElementTextureData* texPtr = nullptr;
        const auto found = c.idToIndex.find(p->material);
        if (found != c.idToIndex.end() && c.catalog[found->second].texture.isValid()) {
            texPtr = &c.catalog[found->second].texture;
        }

        const rm::materials::TextureRGBA rgba = rm::materials::resolveElementPixelColor(
            c.world.materials(), p->material, texPtr, p->x, p->y);

        const std::uint32_t argb =
            (static_cast<std::uint32_t>(rgba.a) << 24) |
            (static_cast<std::uint32_t>(rgba.r) << 16) |
            (static_cast<std::uint32_t>(rgba.g) << 8) |
            static_cast<std::uint32_t>(rgba.b);

        buf[static_cast<std::size_t>(py) * static_cast<std::size_t>(c.width) + static_cast<std::size_t>(px)] =
            static_cast<jint>(argb);
    }

    env->ReleaseIntArrayElements(outPixels, buf, 0);
}

} // extern "C"
