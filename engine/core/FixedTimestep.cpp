#include "FixedTimestep.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace realmatter {

FixedTimestep::FixedTimestep(
    const FixedTimestepConfig& config
) : config_(config) {

    if (!std::isfinite(config_.fixed_delta_seconds) ||
        config_.fixed_delta_seconds <= 0.0 ||
        !std::isfinite(config_.max_frame_delta_seconds) ||
        config_.max_frame_delta_seconds <= 0.0 ||
        config_.max_steps_per_frame == 0) {
        throw std::invalid_argument(
            "Invalid FixedTimestep configuration"
        );
    }
}

FrameAdvanceResult FixedTimestep::advance(
    double frame_delta_seconds,
    const std::function<void(double)>& step
) {
    if (!step) {
        throw std::invalid_argument("Step callback is empty");
    }

    FrameAdvanceResult result;

    if (!std::isfinite(frame_delta_seconds) ||
        frame_delta_seconds < 0.0) {
        frame_delta_seconds = 0.0;
    }

    if (frame_delta_seconds > config_.max_frame_delta_seconds) {
        result.discarded_seconds =
            frame_delta_seconds - config_.max_frame_delta_seconds;

        frame_delta_seconds = config_.max_frame_delta_seconds;
    }

    accumulator_ += frame_delta_seconds;

    const double epsilon =
        config_.fixed_delta_seconds * 1e-12;

    while (accumulator_ + epsilon >=
               config_.fixed_delta_seconds &&
           result.steps < config_.max_steps_per_frame) {

        step(config_.fixed_delta_seconds);

        accumulator_ -= config_.fixed_delta_seconds;

        if (accumulator_ < 0.0 &&
            accumulator_ > -epsilon) {
            accumulator_ = 0.0;
        }

        ++result.steps;
    }

    result.accumulated_seconds = accumulator_;

    result.interpolation_alpha = std::clamp(
        accumulator_ / config_.fixed_delta_seconds,
        0.0,
        1.0
    );

    result.overloaded =
        accumulator_ + epsilon >= config_.fixed_delta_seconds;

    return result;
}

void FixedTimestep::reset() {
    accumulator_ = 0.0;
}

const FixedTimestepConfig& FixedTimestep::config() const {
    return config_;
}

}
