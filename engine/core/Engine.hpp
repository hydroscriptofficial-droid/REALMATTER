#pragma once

#include "FixedTimestep.hpp"
#include "../world/World.hpp"

namespace realmatter {

class Engine {
public:
    Engine();

    bool initialize();
    void shutdown();

    bool isInitialized() const;

    FrameAdvanceResult advanceFrame(double frame_delta_seconds);

    const World& world() const;

private:
    bool initialized_ = false;
    FixedTimestep timestep_;
    World world_;
};

}
