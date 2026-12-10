#include "Engine.hpp"

#include <iomanip>
#include <iostream>

int main() {
    realmatter::Engine engine;

    std::cout << "REALMATTER Engine v0.2\n";

    if (!engine.initialize()) {
        std::cerr << "Engine initialization failed\n";
        return 1;
    }

    const auto frame = engine.advanceFrame(1.0 / 30.0);

    std::cout << "Fixed timestep: 60 Hz\n";
    std::cout << "World chunks: "
              << realmatter::World::chunkCount() << '\n';

    std::cout << "Simulation steps: "
              << frame.steps << '\n';

    std::cout << "World ticks: "
              << engine.world().simulationTicks() << '\n';

    for (std::size_t i = 0;
         i < realmatter::World::chunkCount(); ++i) {
        std::cout << "Chunk " << i
                  << ": "
                  << engine.world().chunk(i).simulationTicks()
                  << " ticks\n";
    }

    std::cout << "Overloaded: "
              << (frame.overloaded ? "YES" : "NO")
              << '\n';

    engine.shutdown();

    return 0;
}
