#include "core/application.h"
#include <iostream>

int main() {
    Application app;

    if (!app.initialize()) {
        std::cerr << "Failed to initialize application" << std::endl;
        return -1;
    }

    std::cout << "Rover Visualizer started successfully!" << std::endl;
    std::cout << "Controls:" << std::endl;
    std::cout << "  WASD - Move camera" << std::endl;
    std::cout << "  Mouse drag - Rotate camera" << std::endl;
    std::cout << "  Scroll - Zoom" << std::endl;
    std::cout << "  R - Reset camera" << std::endl;
    std::cout << "  ESC - Exit" << std::endl;

    app.run();

    std::cout << "Rover Visualizer closed" << std::endl;
    return 0;
}

