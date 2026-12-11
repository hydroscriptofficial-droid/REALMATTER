#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace rm::simulation {

struct StepConfig {
    double fixedDeltaSeconds{1.0 / 60.0};
    double maxFrameDeltaSeconds{0.25};
    std::uint32_t maxSubstepsPerFrame{8};
};

struct StepResult {
    std::uint32_t stepsExecuted{0};
    double accumulatorSeconds{0.0};
    bool clampedFrameDelta{false};
    bool hitSubstepCap{false};
};

class StepRunner {
public:
    explicit StepRunner(const StepConfig& config = StepConfig{}) noexcept;

    bool setConfig(const StepConfig& config) noexcept;
    const StepConfig& config() const noexcept;

    template <typename StepFn>
    StepResult advance(double rawFrameDeltaSeconds, StepFn&& onFixedStep) {
        StepResult result{};
        if (!valid_ || rawFrameDeltaSeconds <= 0.0) {
            result.accumulatorSeconds = accumulator_;
            return result;
        }

        double dt = rawFrameDeltaSeconds;
        if (dt > config_.maxFrameDeltaSeconds) {
            dt = config_.maxFrameDeltaSeconds;
            result.clampedFrameDelta = true;
        }

        accumulator_ += dt;

        const double epsilon = std::max(1e-12, config_.fixedDeltaSeconds * 1e-9);

        std::uint32_t executed = 0;
        while ((accumulator_ + epsilon) >= config_.fixedDeltaSeconds) {
            if (executed >= config_.maxSubstepsPerFrame) {
                result.hitSubstepCap = true;
                break;
            }
            onFixedStep(config_.fixedDeltaSeconds);
            accumulator_ -= config_.fixedDeltaSeconds;
            if (accumulator_ < 0.0) {
                accumulator_ = 0.0;
            }
            ++executed;
        }

        result.stepsExecuted = executed;
        result.accumulatorSeconds = accumulator_;
        return result;
    }

    double accumulatorSeconds() const noexcept;
    void resetAccumulator() noexcept;
    bool isValidConfig() const noexcept;

private:
    static bool isValidStepConfig(const StepConfig& cfg) noexcept;

    StepConfig config_{};
    double accumulator_{0.0};
    bool valid_{true};
};

} // namespace rm::simulation
