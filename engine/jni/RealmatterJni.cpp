#include <jni.h>
#ifdef __ANDROID__
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#endif

#include "materials/ElementTexture.hpp"
#include "materials/ReactionSystem.hpp"
#include "materials/elements/ElementRegistry.hpp"
#include "simulation/SimulationWorld.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

struct EngineContext {
    rm::simulation::SimulationWorld world{};
    std::vector<rm::materials::elements::ElementEntry> catalog{};
    std::unordered_map<rm::materials::MaterialId, std::size_t> idToIndex{};
    std::uint64_t rngState{0x9E3779B97F4A7C15ULL};
    int width{240};
    int height{136};
    bool ready{false};
};

EngineContext& ctx() {
    static EngineContext instance;
    return instance;
}

#ifdef __ANDROID__
void loadAndroidAssetTextures(AAssetManager* mgr, std::vector<rm::materials::elements::ElementEntry>& catalog) {
    if (mgr == nullptr) {
        return;
    }
    for (auto& entry : catalog) {
        const std::string assetPath = "textures/elements/" + entry.name + ".rmtex";
        AAsset* asset = AAssetManager_open(mgr, assetPath.c_str(), AASSET_MODE_BUFFER);
        if (asset != nullptr) {
            const off_t len = AAsset_getLength(asset);
            if (len > 0) {
                std::string text(static_cast<std::size_t>(len), '\0');
                const int readBytes = AAsset_read(asset, text.data(), static_cast<size_t>(len));
                if (readBytes > 0) {
                    auto parsed = rm::materials::parseElementTextureText(text);
                    if (parsed.isValid()) {
                        entry.texture = std::move(parsed);
                    }
                }
            }
            AAsset_close(asset);
        }
    }
}
#endif

void applyCohesionAndSettling(EngineContext& c, float dt) {
    auto& pool = c.world.poolMutable();
    const auto& grid = c.world.grid();
    const std::size_t cap = pool.capacity();

    rm::particles::SlotIndex neighbors[24]{};

    for (std::size_t i = 0; i < cap; ++i) {
        const auto idx = static_cast<rm::particles::SlotIndex>(i);
        auto* p = pool.getMutable(idx);
        if (p == nullptr || p->active == 0) {
            continue;
        }
        const auto& mat = c.world.materials().getMaterial(p->material);
        if ((mat.flags & rm::materials::MAT_FLAG_STATIC) != 0) {
            continue;
        }

        const std::size_t neighborCount = grid.queryRadius(p->x, p->y, 2.4f, neighbors, 24);

        float pullX = 0.0f;
        float pullY = 0.0f;
        float avgVx = 0.0f;
        float avgVy = 0.0f;
        int sameCount = 0;

        for (std::size_t n = 0; n < neighborCount; ++n) {
            const auto nIdx = neighbors[n];
            if (nIdx == idx) {
                continue;
            }
            const auto* q = pool.get(nIdx);
            if (q == nullptr || q->active == 0 || q->material != p->material) {
                continue;
            }
            const float dx = q->x - p->x;
            const float dy = q->y - p->y;
            const float distSq = dx * dx + dy * dy;
            if (distSq > 0.0001f && distSq < 5.76f) {
                const float dist = std::sqrt(distSq);
                if (dist > 1.05f) {
                    const float strength = (dist - 1.05f) / dist;
                    pullX += dx * strength;
                    pullY += dy * strength;
                }
                avgVx += q->vx;
                avgVy += q->vy;
                ++sameCount;
            }
        }

        if (sameCount > 0) {
            const float inv = 1.0f / static_cast<float>(sameCount);
            avgVx *= inv;
            avgVy *= inv;

            if (mat.phase == rm::materials::MaterialPhase::Liquid) {
                p->vx += pullX * 28.0f * dt + (avgVx - p->vx) * 0.25f;
                p->vy += pullY * 22.0f * dt + (avgVy - p->vy) * 0.20f;
                if (p->y >= static_cast<float>(c.height - 3) && p->vy < 0.0f) {
                    p->vy *= 0.2f;
                }
            } else if (mat.phase == rm::materials::MaterialPhase::Solid ||
                       mat.phase == rm::materials::MaterialPhase::Radioactive) {
                p->vx *= 0.85f;
                if (p->y >= static_cast<float>(c.height - 3) && p->vy < 0.0f) {
                    p->vy = 0.0f;
                }
            }
        }
    }
}

void ensureInitialized(int width, int height) {
    auto& c = ctx();
    c.width = std::max(96, width);
    c.height = std::max(64, height);

    rm::simulation::WorldConfig cfg{};
    cfg.width = static_cast<float>(c.width);
    cfg.height = static_cast<float>(c.height);
    cfg.cellSize = 3.0f;
    cfg.maxCellCapacity = 64;
    cfg.gravityY = 120.0f;
    cfg.maxParticles = 12288;
    cfg.payloadBudgetBytes = 12288u * rm::particles::ParticlePool::bytesPerSlot();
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
Java_com_realmatter_v2_NativeEngine_nativeInit(JNIEnv* env, jclass, jobject assetManager, jint width, jint height) {
    ensureInitialized(static_cast<int>(width), static_cast<int>(height));
#ifdef __ANDROID__
    if (assetManager != nullptr) {
        AAssetManager* mgr = AAssetManager_fromJava(env, assetManager);
        loadAndroidAssetTextures(mgr, ctx().catalog);
    }
#else
    (void)env;
    (void)assetManager;
#endif
}

JNIEXPORT void JNICALL
Java_com_realmatter_v2_NativeEngine_nativeStep(JNIEnv*, jclass, jfloat dt) {
    auto& c = ctx();
    if (!c.ready) {
        ensureInitialized(c.width, c.height);
    }
    const float clampedDt = std::clamp(static_cast<float>(dt), 0.005f, 0.033f);
    c.world.update(static_cast<double>(clampedDt));
    (void)rm::materials::processAllElementReactions(c.world, clampedDt, c.rngState);
    applyCohesionAndSettling(c, clampedDt);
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
    const int r = std::clamp(static_cast<int>(radius), 1, 10);
    const bool isSubatomic = (matId == 134 || matId == 135);

    for (int dy = -r; dy <= r; ++dy) {
        for (int dx = -r; dx <= r; ++dx) {
            if (dx * dx + dy * dy > r * r) {
                continue;
            }
            // ถ้าเป็น proton หรือ neutron ให้ยิงพุ่งออกด้วยความเร็วสูงเพื่อชนทำปฏิกิริยา
            if (isSubatomic && ((dx + dy) & 1) != 0) {
                continue;
            }
            const float px = std::floor(static_cast<float>(x)) + static_cast<float>(dx) + 0.5f;
            const float py = std::floor(static_cast<float>(y)) + static_cast<float>(dy) + 0.5f;
            if (px < 1.0f || py < 1.0f || px >= static_cast<float>(c.width - 1) || py >= static_cast<float>(c.height - 1)) {
                continue;
            }
            rm::particles::ParticleSlot slot{};
            slot.x = px;
            slot.y = py;
            if (isSubatomic) {
                const std::uint32_t h = static_cast<std::uint32_t>((dx + 17) * 73856093 ^ (dy + 31) * 19349663);
                const float angle = static_cast<float>(h % 628u) * 0.01f;
                slot.vx = std::cos(angle) * 75.0f;
                slot.vy = std::sin(angle) * 75.0f;
            }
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

JNIEXPORT jint JNICALL
Java_com_realmatter_v2_NativeEngine_nativeGetElementColor(JNIEnv*, jclass, jint index) {
    auto& c = ctx();
    const auto idx = static_cast<std::size_t>(index);
    if (idx >= c.catalog.size()) {
        return static_cast<jint>(0xFF888888u);
    }
    const auto& col = c.catalog[idx].definition.baseColor;
    const std::uint32_t argb =
        (0xFFu << 24) |
        (static_cast<std::uint32_t>(col.r) << 16) |
        (static_cast<std::uint32_t>(col.g) << 8) |
        static_cast<std::uint32_t>(col.b);
    return static_cast<jint>(argb);
}

JNIEXPORT jstring JNICALL
Java_com_realmatter_v2_NativeEngine_nativeGetElementSymbol(JNIEnv* env, jclass, jint index) {
    auto& c = ctx();
    const auto idx = static_cast<std::size_t>(index);
    if (idx >= c.catalog.size()) {
        return env->NewStringUTF("?");
    }
    const auto& e = c.catalog[idx];
    if (e.atomicNumber > 0) {
        const std::string s = std::to_string(e.atomicNumber) + " " + e.symbol;
        return env->NewStringUTF(s.c_str());
    }
    return env->NewStringUTF(e.symbol.c_str());
}

JNIEXPORT jstring JNICALL
Java_com_realmatter_v2_NativeEngine_nativeGetElementName(JNIEnv* env, jclass, jint index) {
    auto& c = ctx();
    const auto idx = static_cast<std::size_t>(index);
    if (idx >= c.catalog.size()) {
        return env->NewStringUTF("unknown");
    }
    return env->NewStringUTF(c.catalog[idx].name.c_str());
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

    const jint bg = static_cast<jint>(0xFF0D1117u);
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
