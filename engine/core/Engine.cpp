#include "Engine.hpp"

namespace realmatter {

Engine::Engine()
    : initialized_(false) {}

bool Engine::initialize() {
    initialized_ = true;
    return initialized_;
}

void Engine::shutdown() {
    initialized_ = false;
}

bool Engine::isInitialized() const {
    return initialized_;
}

}
