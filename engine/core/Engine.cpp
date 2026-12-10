#include "Engine.hpp"

namespace realmatter {

Engine::Engine() = default;

bool Engine::initialize() {
    if (initialized_) {
        return true;
    }

    world_ = World{};
    timestep_.reset();

    initialized_ = true;
    return true;
}

void Engine::shutdown() {
    initialized_ = false;
    timestep_.reset();
}

bool Engine::isInitialized() const {
    return initialized_;
}

FrameAdvanceResult Engine::advanceFrame(
    double frame_delta_seconds
) {
    if (!initialized_) {
        return {};
    }

    return timestep_.advance(
        frame_delta_seconds,
        [this](double fixed_delta) {
            world_.simulateStep(fixed_delta);
        }
    );
}

const World& Engine::world() const {
    return world_;
}

}
