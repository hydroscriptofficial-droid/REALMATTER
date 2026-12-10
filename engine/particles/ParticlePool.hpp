#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace realmatter {

struct ParticleHandle {
    std::uint32_t index = UINT32_MAX;
    std::uint64_t generation = 0;
};

struct ParticleSnapshot {
    float x = 0.0f;
    float y = 0.0f;
    float velocity_x = 0.0f;
    float velocity_y = 0.0f;
    float mass = 0.0f;
    std::uint32_t material_id = 0;
};

struct ParticlePoolStats {
    std::size_t capacity = 0;
    std::size_t active = 0;
    std::size_t available = 0;
    std::size_t bytes_per_particle_slot = 0;
    std::size_t estimated_payload_bytes = 0;
};

class ParticlePool {
public:
    explicit ParticlePool(std::size_t capacity);

    ParticlePool(
        std::size_t capacity,
        std::size_t memory_budget_bytes
    );

    static constexpr std::size_t bytesPerParticleSlot() noexcept {
        return sizeof(float) * 5 +
               sizeof(std::uint32_t) +
               sizeof(std::uint64_t) +
               sizeof(std::uint8_t) +
               sizeof(std::uint32_t);
    }

    static bool calculatePayloadBytes(
        std::size_t capacity,
        std::size_t& output_bytes
    ) noexcept;

    std::optional<ParticleHandle> create(
        float x,
        float y,
        float velocity_x,
        float velocity_y,
        float mass,
        std::uint32_t material_id
    );

    bool destroy(ParticleHandle handle);

    bool read(
        ParticleHandle handle,
        ParticleSnapshot& output
    ) const;

    bool setKinematics(
        ParticleHandle handle,
        float x,
        float y,
        float velocity_x,
        float velocity_y
    );

    bool setMass(ParticleHandle handle, float mass);

    bool isAlive(ParticleHandle handle) const;

    ParticlePoolStats stats() const;

private:
    bool validHandle(ParticleHandle handle) const;

    std::vector<float> x_;
    std::vector<float> y_;
    std::vector<float> velocity_x_;
    std::vector<float> velocity_y_;
    std::vector<float> mass_;

    std::vector<std::uint32_t> material_id_;
    std::vector<std::uint64_t> generation_;
    std::vector<std::uint8_t> active_;
    std::vector<std::uint32_t> free_indices_;

    std::size_t active_count_ = 0;
};

}
