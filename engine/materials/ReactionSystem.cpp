#include "materials/ReactionSystem.hpp"
#include <cmath>

namespace rm::materials {

namespace {

constexpr MaterialId ID_WATER = 66;
constexpr MaterialId ID_PROTON = 134;
constexpr MaterialId ID_NEUTRON = 135;
constexpr MaterialId ID_URANIUM = 136;
constexpr MaterialId ID_PLUTONIUM = 137;
constexpr MaterialId ID_CESIUM_137 = 144;
constexpr MaterialId ID_STRONTIUM_90 = 145;
constexpr MaterialId ID_IODINE_131 = 146;
constexpr MaterialId ID_TRITIUM = 150;

constexpr MaterialId ID_SAND = 151;
constexpr MaterialId ID_FIRE = 152;
constexpr MaterialId ID_ACID = 153;
constexpr MaterialId ID_LAVA = 154;
constexpr MaterialId ID_ICE = 155;
constexpr MaterialId ID_STEAM = 156;
constexpr MaterialId ID_OIL = 157;
constexpr MaterialId ID_WOOD = 158;
constexpr MaterialId ID_STONE = 159;
constexpr MaterialId ID_GUNPOWDER = 160;
constexpr MaterialId ID_GLASS = 161;
constexpr MaterialId ID_SALT = 162;
constexpr MaterialId ID_MUD = 163;
constexpr MaterialId ID_SMOKE = 164;
constexpr MaterialId ID_ASH = 165;
constexpr MaterialId ID_PLASMA = 166;
constexpr MaterialId ID_C4 = 167;
constexpr MaterialId ID_COOLANT = 168;
constexpr MaterialId ID_METHANE = 171;
constexpr MaterialId ID_LN2 = 172;
constexpr MaterialId ID_OBSIDIAN = 174;
constexpr MaterialId ID_CHARCOAL = 178;
constexpr MaterialId ID_SNOW = 179;
constexpr MaterialId ID_CLAY = 180;
constexpr MaterialId ID_BRICK = 181;
constexpr MaterialId ID_ETHANOL = 184;
constexpr MaterialId ID_THERMITE = 186;

// Periodic Table IDs = 200 + Z
constexpr MaterialId ID_HYDROGEN = 201;
constexpr MaterialId ID_HELIUM = 202;
constexpr MaterialId ID_LITHIUM = 203;
constexpr MaterialId ID_CARBON = 206;
constexpr MaterialId ID_OXYGEN = 208;
constexpr MaterialId ID_SODIUM = 211;
constexpr MaterialId ID_MAGNESIUM = 212;
constexpr MaterialId ID_SILICON = 214;
constexpr MaterialId ID_PHOSPHORUS = 215;
constexpr MaterialId ID_SULFUR = 216;
constexpr MaterialId ID_POTASSIUM = 219;
constexpr MaterialId ID_CALCIUM = 220;
constexpr MaterialId ID_RUBIDIUM = 237;
constexpr MaterialId ID_CESIUM = 255;
constexpr MaterialId ID_GOLD = 279;
constexpr MaterialId ID_PLATINUM = 278;
constexpr MaterialId ID_FRANCIUM = 287;

std::uint32_t nextRand(std::uint64_t& state) noexcept {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return static_cast<std::uint32_t>(state & 0xFFFFFFFFu);
}

float randSigned(std::uint64_t& state) noexcept {
    const float u = static_cast<float>(nextRand(state) & 0xFFFFu) / 32767.5f;
    return u - 1.0f;
}

bool isAlkaliMetal(MaterialId id) noexcept {
    return id == ID_LITHIUM || id == ID_SODIUM || id == ID_POTASSIUM ||
           id == ID_RUBIDIUM || id == ID_CESIUM || id == ID_FRANCIUM;
}

bool isFlammable(MaterialId id) noexcept {
    return id == ID_OIL || id == ID_WOOD || id == ID_GUNPOWDER || id == ID_C4 ||
           id == ID_METHANE || id == ID_CHARCOAL || id == ID_ETHANOL ||
           id == ID_THERMITE || id == ID_HYDROGEN || id == ID_PHOSPHORUS ||
           id == ID_SULFUR || id == ID_MAGNESIUM || id == ID_CARBON;
}

bool isExplosive(MaterialId id) noexcept {
    return id == ID_GUNPOWDER || id == ID_C4 || id == ID_METHANE ||
           id == ID_HYDROGEN || id == ID_ETHANOL || id == ID_THERMITE;
}

bool isAcidResistant(MaterialId id) noexcept {
    return id == ID_ACID || id == ID_GLASS || id == ID_OBSIDIAN ||
           id == ID_GOLD || id == ID_PLATINUM || id == ID_PROTON || id == ID_NEUTRON;
}

bool isCryoAgent(MaterialId id) noexcept {
    return id == ID_COOLANT || id == ID_LN2 || id == ID_ICE || id == ID_SNOW;
}

bool isHeatSource(MaterialId id, float temp) noexcept {
    return id == ID_FIRE || id == ID_LAVA || id == ID_PLASMA || temp > 580.0f;
}

void spawnSecondary(
    rm::simulation::SimulationWorld& world,
    MaterialId matId,
    float x,
    float y,
    float vx,
    float vy,
    float temp) noexcept {
    const auto& cfg = world.config();
    if (x < 1.0f || y < 1.0f || x >= cfg.width - 1.0f || y >= cfg.height - 1.0f) {
        return;
    }
    const auto& def = world.materials().getMaterial(matId);
    rm::particles::ParticleSlot s{};
    s.x = x;
    s.y = y;
    s.vx = vx;
    s.vy = vy;
    s.mass = 1.0f;
    s.temperature = temp;
    s.maxLife = def.defaultMaxLife;
    s.material = matId;
    s.active = 1;
    (void)world.spawnParticle(s, nullptr);
}

void triggerBlastWave(
    rm::simulation::SimulationWorld& world,
    float cx,
    float cy,
    float radius,
    float force,
    float heatAdd) noexcept {
    auto& pool = world.poolMutable();
    const auto& grid = world.grid();
    rm::particles::SlotIndex nearby[48]{};
    const std::size_t count = grid.queryRadius(cx, cy, radius, nearby, 48);
    for (std::size_t k = 0; k < count; ++k) {
        auto* other = pool.getMutable(nearby[k]);
        if (other == nullptr || other->active == 0) {
            continue;
        }
        const float dx = other->x - cx;
        const float dy = other->y - cy;
        const float dist = std::sqrt(dx * dx + dy * dy) + 0.25f;
        const float falloff = 1.0f - std::fmin(dist / radius, 1.0f);
        other->vx += (dx / dist) * force * falloff;
        other->vy += (dy / dist) * force * falloff - 15.0f * falloff;
        other->temperature += heatAdd * falloff;
    }
}

} // namespace

ReactionStats processAllElementReactions(
    rm::simulation::SimulationWorld& world,
    float dt,
    std::uint64_t& rngState) noexcept {
    ReactionStats stats{};
    if (!world.isInitialized()) {
        return stats;
    }

    auto& pool = world.poolMutable();
    const auto& grid = world.grid();
    const auto& materials = world.materials();
    const std::size_t cap = pool.capacity();

    rm::particles::SlotIndex neighbors[16]{};

    for (std::size_t i = 0; i < cap; ++i) {
        const auto idx = static_cast<rm::particles::SlotIndex>(i);
        auto* p = pool.getMutable(idx);
        if (p == nullptr || p->active == 0) {
            continue;
        }

        const MaterialId matA = p->material;
        const auto& defA = materials.getMaterial(matA);
        const bool isRadA = (defA.flags & MAT_FLAG_RADIOACTIVE) != 0;

        // 1. ปฏิกิริยาตามอุณหภูมิของทุกธาตุ (Universal Thermal Phase & Combustion)
        if (matA == ID_WATER && p->temperature >= 373.15f) {
            p->material = ID_STEAM;
            p->maxLife = materials.getMaterial(ID_STEAM).defaultMaxLife;
            p->life = 0.0f;
            ++stats.thermalReactions;
            continue;
        }
        if (matA == ID_WATER && p->temperature <= 265.0f) {
            p->material = ID_ICE;
            ++stats.thermalReactions;
            continue;
        }
        if ((matA == ID_ICE || matA == ID_SNOW) && p->temperature >= 285.0f) {
            p->material = ID_WATER;
            ++stats.thermalReactions;
            continue;
        }
        if (matA == ID_STEAM && p->temperature <= 320.0f && p->life > 1.5f) {
            p->material = ID_WATER;
            p->maxLife = 0.0f;
            ++stats.thermalReactions;
            continue;
        }
        if ((matA == ID_SAND || matA == ID_SILICON) && p->temperature >= 1200.0f) {
            p->material = ID_GLASS;
            ++stats.thermalReactions;
            continue;
        }
        if (matA == ID_CLAY && p->temperature >= 900.0f) {
            p->material = ID_BRICK;
            ++stats.thermalReactions;
            continue;
        }
        if (matA == ID_LAVA && p->temperature <= 550.0f) {
            p->material = ID_OBSIDIAN;
            ++stats.thermalReactions;
            continue;
        }
        if (isFlammable(matA) && p->temperature >= 560.0f) {
            if (isExplosive(matA)) {
                p->material = ID_PLASMA;
                p->maxLife = 1.4f;
                p->life = 0.0f;
                p->temperature += 600.0f;
                triggerBlastWave(world, p->x, p->y, 12.0f, 95.0f, 350.0f);
                spawnSecondary(world, ID_FIRE, p->x + randSigned(rngState) * 2.0f, p->y - 1.5f,
                    randSigned(rngState) * 35.0f, -40.0f, 900.0f);
            } else {
                p->material = ID_FIRE;
                p->maxLife = 2.0f;
                p->life = 0.0f;
                if ((nextRand(rngState) & 3u) == 0u) {
                    spawnSecondary(world, (matA == ID_WOOD) ? ID_ASH : ID_SMOKE,
                        p->x, p->y - 1.5f, randSigned(rngState) * 12.0f, -25.0f, 450.0f);
                }
            }
            ++stats.thermalReactions;
            continue;
        }
        // หลอมละลายธาตุอื่น ๆ ที่มีจุดหลอมเหลวเมื่อร้อนจัด
        if (defA.meltTemperature > 0.0f && p->temperature > defA.meltTemperature &&
            defA.phase == MaterialPhase::Solid && (defA.flags & MAT_FLAG_STATIC) == 0) {
            p->material = ID_LAVA;
            ++stats.thermalReactions;
            continue;
        }

        // 2. ค้นหาอนุภาคข้างเคียงเพื่อทำปฏิกิริยา (รองรับทั้งจาก SpatialGrid และ fallback กรณี grid ยังไม่ถูก rebuild ในเฟรมนี้)
        const float queryR = (matA == ID_PROTON || matA == ID_NEUTRON) ? 3.5f : 2.1f;
        std::size_t nCount = 0;
        if (grid.isConfigured() && grid.totalInsertedThisStep() > 0) {
            nCount = grid.queryRadius(p->x, p->y, queryR, neighbors, 16);
        } else {
            const float queryRSq = queryR * queryR;
            for (std::size_t j = 0; j < cap && nCount < 16; ++j) {
                if (j == i) {
                    continue;
                }
                const auto* cand = pool.get(static_cast<rm::particles::SlotIndex>(j));
                if (cand == nullptr || cand->active == 0) {
                    continue;
                }
                const float dx = cand->x - p->x;
                const float dy = cand->y - p->y;
                if (dx * dx + dy * dy <= queryRSq) {
                    neighbors[nCount++] = static_cast<rm::particles::SlotIndex>(j);
                }
            }
        }

        for (std::size_t k = 0; k < nCount; ++k) {
            const auto nIdx = neighbors[k];
            if (nIdx == idx) {
                continue;
            }
            auto* q = pool.getMutable(nIdx);
            if (q == nullptr || q->active == 0) {
                continue;
            }

            const MaterialId matB = q->material;
            if (matA == matB) {
                continue;
            }

            const auto& defB = materials.getMaterial(matB);
            const bool isRadB = (defB.flags & MAT_FLAG_RADIOACTIVE) != 0;

            // === A. ปฏิกิริยานิวเคลียร์: Neutron / Proton + ธาตุกัมมันตรังสี ===
            if ((matA == ID_NEUTRON || matA == ID_PROTON) && isRadB) {
                const float rx = q->x;
                const float ry = q->y;

                // แตกตัวนิวเคลียร์ (Fission / Spallation): ปลดปล่อยพลังงาน + นิวตรอนลูกโซ่ + ไอโซโทปผลพลอยได้
                const std::uint32_t roll = nextRand(rngState) % 4u;
                q->material = (roll == 0u) ? ID_PLASMA :
                              (roll == 1u) ? ID_CESIUM_137 :
                              (roll == 2u) ? ID_STRONTIUM_90 : ID_IODINE_131;
                q->temperature += 1400.0f;
                if (q->material == ID_PLASMA) {
                    q->maxLife = 1.6f;
                    q->life = 0.0f;
                }

                // อนุภาคที่ยิงชนเปลี่ยนเป็นพลังงาน/นิวตรอนใหม่
                p->material = ID_FIRE;
                p->maxLife = 1.8f;
                p->life = 0.0f;
                p->temperature += 1200.0f;

                // เชื้อเพลิงฟิสไซล์หลัก (U-235, Pu-239) แตกตัวให้นิวตรอนลูกโซ่ 3 ตัว ส่วนไอโซโทปอื่นให้ 2 ตัว
                const int chainNeutrons = (matB == ID_URANIUM || matB == ID_PLUTONIUM) ? 3 : 2;
                for (int nSpawn = 0; nSpawn < chainNeutrons; ++nSpawn) {
                    const float angle = randSigned(rngState) * 3.14159f;
                    const float speed = 55.0f + static_cast<float>(nextRand(rngState) % 40u);
                    spawnSecondary(world, ID_NEUTRON,
                        rx + std::cos(angle) * 2.0f,
                        ry + std::sin(angle) * 2.0f,
                        std::cos(angle) * speed,
                        std::sin(angle) * speed,
                        1000.0f);
                }

                triggerBlastWave(world, rx, ry, 14.0f, 110.0f, 450.0f);
                ++stats.nuclearReactions;
                break;
            }

            // === B. ปฏิกิริยาฟิวชัน: Proton + Neutron หรือ Proton + Tritium/Hydrogen ===
            if ((matA == ID_PROTON && matB == ID_NEUTRON) ||
                (matA == ID_PROTON && (matB == ID_TRITIUM || matB == ID_HYDROGEN))) {
                q->material = ID_HELIUM;
                q->temperature += 1800.0f;
                p->material = ID_PLASMA;
                p->maxLife = 1.5f;
                p->life = 0.0f;
                p->temperature += 1800.0f;
                spawnSecondary(world, ID_NEUTRON, p->x, p->y - 1.5f,
                    randSigned(rngState) * 65.0f, -55.0f, 1200.0f);
                triggerBlastWave(world, p->x, p->y, 11.0f, 85.0f, 300.0f);
                ++stats.nuclearReactions;
                break;
            }

            // === C. ธาตุกัมมันตรังสีแผ่รังสีกระตุ้นและปล่อยนิวตรอนเองเมื่อร้อนจัด ===
            if (isRadA && p->temperature > 750.0f && (nextRand(rngState) % 35u) == 0u) {
                const float angle = randSigned(rngState) * 3.14159f;
                spawnSecondary(world, ID_NEUTRON,
                    p->x + std::cos(angle) * 1.8f,
                    p->y + std::sin(angle) * 1.8f,
                    std::cos(angle) * 50.0f,
                    std::sin(angle) * 50.0f,
                    800.0f);
                ++stats.nuclearReactions;
            }

            // === D. โลหะแอลคาไล (Li, Na, K, Rb, Cs, Fr) + น้ำ/กรด/น้ำแข็ง -> ระเบิดรุนแรง ===
            if (isAlkaliMetal(matA) && (matB == ID_WATER || matB == ID_ACID || matB == ID_ICE)) {
                p->material = ID_PLASMA;
                p->maxLife = 1.4f;
                p->life = 0.0f;
                p->temperature += 950.0f;
                q->material = ID_HYDROGEN;
                q->temperature += 750.0f;
                triggerBlastWave(world, p->x, p->y, 11.0f, 90.0f, 280.0f);
                ++stats.chemicalReactions;
                break;
            }

            // === D2. แคลเซียม (Ca) + น้ำ/กรด -> ก๊าซไฮโดรเจน + ความร้อน ===
            if (matA == ID_CALCIUM && (matB == ID_WATER || matB == ID_ACID)) {
                q->material = ID_HYDROGEN;
                q->temperature += 350.0f;
                p->material = ID_SALT;
                p->temperature += 350.0f;
                ++stats.chemicalReactions;
                break;
            }

            // === E. กรด (Acid) กัดกร่อนสสารและโลหะเกือบทุกชนิด ===
            if (matA == ID_ACID && !isAcidResistant(matB)) {
                q->material = (defB.phase == MaterialPhase::Liquid) ? ID_SMOKE : ID_HYDROGEN;
                q->maxLife = 3.5f;
                q->life = 0.0f;
                q->temperature += 120.0f;
                if ((nextRand(rngState) & 1u) == 0u) {
                    p->material = ID_SMOKE;
                    p->maxLife = 3.0f;
                    p->life = 0.0f;
                }
                ++stats.chemicalReactions;
                break;
            }

            // === F. น้ำ + ทราย/เถ้า -> โคลน, น้ำ + ลาวา -> ออบซิเดียน+ไอน้ำ, น้ำ + ไฟ -> ไอน้ำ ===
            if (matA == ID_WATER) {
                if (matB == ID_SAND || matB == ID_ASH) {
                    q->material = ID_MUD;
                    p->material = ID_MUD;
                    ++stats.chemicalReactions;
                    break;
                }
                if (matB == ID_LAVA) {
                    q->material = ID_OBSIDIAN;
                    p->material = ID_STEAM;
                    p->maxLife = 5.0f;
                    p->life = 0.0f;
                    ++stats.chemicalReactions;
                    break;
                }
                if (matB == ID_FIRE) {
                    q->material = ID_SMOKE;
                    q->maxLife = 3.0f;
                    p->material = ID_STEAM;
                    p->maxLife = 5.0f;
                    p->life = 0.0f;
                    ++stats.chemicalReactions;
                    break;
                }
                if (matB == ID_SALT) {
                    q->material = ID_WATER;
                    ++stats.chemicalReactions;
                    break;
                }
            }

            // === G. ไฮโดรเจน + ออกซิเจน + ความร้อน/ประกายไฟ -> น้ำ + ระเบิด ===
            if (matA == ID_HYDROGEN && matB == ID_OXYGEN && (p->temperature > 420.0f || q->temperature > 420.0f)) {
                p->material = ID_WATER;
                q->material = ID_FIRE;
                q->maxLife = 1.5f;
                q->life = 0.0f;
                triggerBlastWave(world, p->x, p->y, 9.0f, 70.0f, 250.0f);
                ++stats.chemicalReactions;
                break;
            }

            // === H. แหล่งความร้อน (Fire / Lava / Plasma) จุดไฟและถ่ายเทความร้อนให้ทุกธาตุ ===
            if (isHeatSource(matA, p->temperature)) {
                q->temperature += 320.0f * dt * 20.0f;
                if (isFlammable(matB)) {
                    q->material = isExplosive(matB) ? ID_PLASMA : ID_FIRE;
                    q->maxLife = 2.0f;
                    q->life = 0.0f;
                    if (isExplosive(matB)) {
                        triggerBlastWave(world, q->x, q->y, 11.0f, 85.0f, 300.0f);
                    }
                    ++stats.chemicalReactions;
                    break;
                }
            }

            // === I. สารทำความเย็น (Coolant / Liquid Nitrogen) ลดอุณหภูมิและดับไฟทุกธาตุ ===
            if (isCryoAgent(matA)) {
                q->temperature = std::fmax(77.0f, q->temperature - 280.0f * dt * 20.0f);
                if (matB == ID_FIRE || matB == ID_PLASMA) {
                    q->material = ID_SMOKE;
                    q->maxLife = 2.5f;
                    q->life = 0.0f;
                    ++stats.chemicalReactions;
                    break;
                }
                if (matB == ID_LAVA) {
                    q->material = ID_STONE;
                    ++stats.chemicalReactions;
                    break;
                }
                if (matB == ID_WATER && matA == ID_LN2) {
                    q->material = ID_ICE;
                    ++stats.chemicalReactions;
                    break;
                }
            }

            // === J. การแลกเปลี่ยนความร้อนและประจุไฟฟ้าระหว่างทุกธาตุที่สัมผัสกัน ===
            const float tempDiff = p->temperature - q->temperature;
            if (std::fabs(tempDiff) > 5.0f) {
                const float transfer = tempDiff * 0.15f;
                p->temperature -= transfer;
                q->temperature += transfer;
            }
        }
    }

    return stats;
}

} // namespace rm::materials
