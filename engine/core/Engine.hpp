#pragma once

#include <cstdint>

namespace realmatter {

class Engine {
public:
    Engine();
    bool initialize();
    void shutdown();
    bool isInitialized() const;

private:
    bool initialized_;
};

}
