#include "simulation/StepRunner.hpp"
#include <cmath>

namespace rm::simulation {

bool StepRunner::isValidStepConfig(const StepConfig& cfg) noexcept {
    if (!std::isfinite(cfg.fixedDeltaSeconds) || cfg.fixedDeltaSeconds <= 0.0) {
        return false;
    }
    if (!std::isfinite(cfg.maxFrameDeltaSeconds) || cfg.maxFrameDeltaSeconds <= 0.0) {
        return false;
    }
    if (cfg.maxSubstepsPerFrame == 0) {
        return false;
    }
    return true;
}

StepRunner::StepRunner(const StepConfig& config) noexcept {
    valid_ = setConfig(config);
}

bool StepRunner::setConfig(const StepConfig& config) noexcept {
    if (!isValidStepConfig(config)) {
        valid_ = false;
        return false;
    }
    config_ = config;
    valid_ = true;
    return true;
}

const StepConfig& StepRunner::config() const noexcept {
    return config_;
}

double StepRunner::accumulatorSeconds() const noexcept {
    return accumulator_;
}

void StepRunner::resetAccumulator() noexcept {
    accumulator_ = 0.0;
}

bool StepRunner::isValidConfig() const noexcept {
    return valid_;
}

} // namespace rm::simulation
