#include "Engine.hpp"
#include <iostream>

int main() {
    realmatter::Engine engine;

    std::cout << "REALMATTER Engine\n";
    std::cout << "Initializing...\n";

    if (!engine.initialize()) {
        std::cerr << "Engine initialization failed.\n";
        return 1;
    }

    std::cout << "Engine initialized successfully.\n";
    std::cout << "C++17 Core: READY\n";

    engine.shutdown();
    return 0;
}
