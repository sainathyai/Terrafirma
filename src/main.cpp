#include "core/application.h"
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    bool debugMode = false;
    
    // Check for debug mode flag
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--debug" || arg == "-d") {
            debugMode = true;
        }
    }
    
    Application app;
    app.setDebugMode(debugMode);

    if (!app.initialize()) {
        std::cerr << "Failed to initialize application" << std::endl;
        return -1;
    }

    std::cout << "Rover Visualizer started successfully!" << std::endl;
    if (debugMode) {
        std::cout << "🔧 DEBUG MODE ENABLED - Verbose logging active" << std::endl;
    }
    std::cout << "Controls:" << std::endl;
    std::cout << "  WASD - Move camera" << std::endl;
    std::cout << "  Mouse drag - Rotate camera" << std::endl;
    std::cout << "  Scroll - Zoom" << std::endl;
    std::cout << "  1-5 - Select rover" << std::endl;
    std::cout << "  R - Reset camera" << std::endl;
    std::cout << "  F - Fit all rovers in view" << std::endl;
    std::cout << "  G - Toggle grid" << std::endl;
    std::cout << "  T - Toggle wireframe terrain" << std::endl;
    std::cout << "  ESC - Exit" << std::endl;
    
    if (!debugMode) {
        std::cout << "\n💡 Tip: Run with --debug flag for verbose logging" << std::endl;
    }

    app.run();

    std::cout << "Rover Visualizer closed" << std::endl;
    return 0;
}

