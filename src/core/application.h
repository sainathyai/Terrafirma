#ifndef APPLICATION_H
#define APPLICATION_H

#include "../network/rover_manager.h"
#include "../data/data_receiver.h"
#include "../data/rover_state.h"
#include "../data/chunk_reassembler.h"
#include "../data/terrain_map.h"
#include "../renderer/renderer.h"
#include "../renderer/camera.h"
#include "../renderer/rover_renderer.h"
#include "../renderer/point_cloud_renderer.h"
#include "../renderer/terrain_renderer.h"
#include "../input/input_handler.h"
#include "../ui/ui_manager.h"
#include <GLFW/glfw3.h>
#include <memory>

class Application {
public:
    Application();
    ~Application();

    // Initialize application
    bool initialize();

    // Run main loop
    void run();

    // Cleanup
    void shutdown();

private:
    GLFWwindow* window_;
    int windowWidth_;
    int windowHeight_;

    // Core components
    std::unique_ptr<RoverManager> roverManager_;
    std::unique_ptr<DataReceiver> dataReceiver_;
    std::unique_ptr<RoverStateManager> stateManager_;
    std::unique_ptr<ChunkReassembler> chunkReassembler_;
    std::unique_ptr<TerrainMap> terrainMap_;

    // Rendering
    std::unique_ptr<Renderer> renderer_;
    std::unique_ptr<Camera> camera_;
    std::unique_ptr<RoverRenderer> roverRenderer_;
    std::unique_ptr<PointCloudRenderer> pointCloudRenderer_;
    std::unique_ptr<TerrainRenderer> terrainRenderer_;
    std::unique_ptr<InputHandler> inputHandler_;
    std::unique_ptr<UIManager> uiManager_;

    // UI state
    int selectedRover_;
    uint8_t commandButtonStates_;

    // Processing
    void processReceivedPackets();
    void updateVisualization();
    void renderFrame();
    void sendButtonCommands();

    // Window callbacks
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
};

#endif // APPLICATION_H

