#include "ParticlePool.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace realmatter {

ParticlePool::ParticlePool(std::size_t capacity)
    : ParticlePool(
          capacity,
          std::numeric_limits<std::size_t>::max()
      ) {}

ParticlePool::ParticlePool(
    std::size_t capacity,
    std::size_t memory_budget_bytes
) {
    if (capacity == 0 ||
        capacity > std::numeric_limits<std::uint32_t>::max()) {
        throw std::invalid_argument(
            "ParticlePool capacity is outside supported range"
        );
    }

    std::size_t required_bytes = 0;

    if (!calculatePayloadBytes(capacity, required_bytes)) {
        throw std::length_error(
            "ParticlePool memory estimate overflow"
        );
    }

    if (required_bytes > memory_budget_bytes) {
        throw std::length_error(
            "ParticlePool exceeds memory budget"
        );
    }

    x_.resize(capacity, 0.0f);
    y_.resize(capacity, 0.0f);
    velocity_x_.resize(capacity, 0.0f);
    velocity_y_.resize(capacity, 0.0f);
    mass_.resize(capacity, 0.0f);

    material_id_.resize(capacity, 0);
    generation_.resize(capacity, 1);
    active_.resize(capacity, 0);

    free_indices_.reserve(capacity);

    // Reverse order makes the first allocated slot index 0.
    for (std::size_t i = capacity; i > 0; --i) {
        free_indices_.push_back(
            static_cast<std::uint32_t>(i - 1)
        );
    }
}

std::optional<ParticleHandle> ParticlePool::create(
    float x,
    float y,
    float velocity_x,
    float velocity_y,
    float mass,
    std::uint32_t material_id
) {
    if (!std::isfinite(x) ||
        !std::isfinite(y) ||
        !std::isfinite(velocity_x) ||
        !std::isfinite(velocity_y) ||
        !std::isfinite(mass) ||
        mass <= 0.0f) {
        return std::nullopt;
    }

    if (free_indices_.empty()) {
        return std::nullopt;
    }

    const std::uint32_t index = free_indices_.back();
    free_indices_.pop_back();

    x_[index] = x;
    y_[index] = y;
    velocity_x_[index] = velocity_x;
    velocity_y_[index] = velocity_y;
    mass_[index] = mass;
    material_id_[index] = material_id;
    active_[index] = 1;

    ++active_count_;

    return ParticleHandle{
        index,
        generation_[index]
    };
}

bool ParticlePool::destroy(ParticleHandle handle) {
    if (!validHandle(handle)) {
        return false;
    }

    const std::uint32_t index = handle.index;

    active_[index] = 0;

    // Invalidate all previously issued handles for this slot.
    ++generation_[index];

    if (generation_[index] == 0) {
        ++generation_[index];
    }

    free_indices_.push_back(index);
    --active_count_;

    return true;
}

bool ParticlePool::read(
    ParticleHandle handle,
    ParticleSnapshot& output
) const {
    if (!validHandle(handle)) {
        return false;
    }

    const std::uint32_t index = handle.index;

    output.x = x_[index];
    output.y = y_[index];
    output.velocity_x = velocity_x_[index];
    output.velocity_y = velocity_y_[index];
    output.mass = mass_[index];
    output.material_id = material_id_[index];

    return true;
}

bool ParticlePool::setKinematics(
    ParticleHandle handle,
    float x,
    float y,
    float velocity_x,
    float velocity_y
) {
    if (!validHandle(handle) ||
        !std::isfinite(x) ||
        !std::isfinite(y) ||
        !std::isfinite(velocity_x) ||
        !std::isfinite(velocity_y)) {
        return false;
    }

    const std::uint32_t index = handle.index;

    x_[index] = x;
    y_[index] = y;
    velocity_x_[index] = velocity_x;
    velocity_y_[index] = velocity_y;

    return true;
}

bool ParticlePool::setMass(
    ParticleHandle handle,
    float mass
) {
    if (!validHandle(handle) ||
        !std::isfinite(mass) ||
        mass <= 0.0f) {
        return false;
    }

    mass_[handle.index] = mass;
    return true;
}

bool ParticlePool::isAlive(ParticleHandle handle) const {
    return validHandle(handle);
}

bool ParticlePool::validHandle(ParticleHandle handle) const {
    if (handle.index >= active_.size()) {
        return false;
    }

    return active_[handle.index] != 0 &&
           generation_[handle.index] == handle.generation;
}

bool ParticlePool::calculatePayloadBytes(
    std::size_t capacity,
    std::size_t& output_bytes
) noexcept {
    output_bytes = 0;

    constexpr std::size_t bytes_per_slot =
        bytesPerParticleSlot();

    if (capacity >
        std::numeric_limits<std::size_t>::max() / bytes_per_slot) {
        return false;
    }

    output_bytes = capacity * bytes_per_slot;
    return true;
}

ParticlePoolStats ParticlePool::stats() const {
    const std::size_t capacity = active_.size();
    std::size_t estimated_bytes = 0;

    if (!calculatePayloadBytes(capacity, estimated_bytes)) {
        estimated_bytes = std::numeric_limits<std::size_t>::max();
    }

    return ParticlePoolStats{
        capacity,
        active_count_,
        free_indices_.size(),
        bytesPerParticleSlot(),
        estimated_bytes
    };
}

}
