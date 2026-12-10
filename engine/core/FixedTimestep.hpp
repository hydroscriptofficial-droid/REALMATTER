#pragma once

#include <cstdint>
#include <functional>

namespace realmatter {

struct FixedTimestepConfig {
    double fixed_delta_seconds = 1.0 / 60.0;
    double max_frame_delta_seconds = 0.25;
    std::uint32_t max_steps_per_frame = 8;
};

struct FrameAdvanceResult {
    std::uint32_t steps = 0;
    double interpolation_alpha = 0.0;
    double accumulated_seconds = 0.0;
    double discarded_seconds = 0.0;
    bool overloaded = false;
};

class FixedTimestep {
public:
    explicit FixedTimestep(
        const FixedTimestepConfig& config = {}
    );

    FrameAdvanceResult advance(
        double frame_delta_seconds,
        const std::function<void(double)>& step
    );

    void reset();

    const FixedTimestepConfig& config() const;

private:
    FixedTimestepConfig config_;
    double accumulator_ = 0.0;
};

}
