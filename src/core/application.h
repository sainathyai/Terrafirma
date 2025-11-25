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
#include "../renderer/grid_renderer.h"
#include "../input/input_handler.h"
#include "../ui/ui_manager.h"
#include <glm/glm.hpp>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <memory>
#include <chrono>
#include <mutex>
#include <map>
#include <vector>

// Forward declaration
class WebServer;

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
    
    // Set debug mode
    void setDebugMode(bool enabled) { debugMode_ = enabled; }
    
    // Web UI control methods
    void selectRover(int roverId) { selectedRover_ = roverId; }
    void resetCamera();
    void toggleFollowMode() { if (camera_) camera_->setFollowMode(!camera_->isFollowMode()); }
    void toggleWireframe() { if (terrainRenderer_) terrainRenderer_->setWireframe(!terrainRenderer_->isWireframe()); }
    void toggleGrid() { if (gridRenderer_) gridRenderer_->setVisible(!gridRenderer_->isVisible()); }
    bool isGridVisible() const { return gridRenderer_ ? gridRenderer_->isVisible() : false; }
    void setButtonCommand(int roverId, int buttonId, bool state);
    void zoomCamera(float delta) { if (camera_) camera_->zoom(delta); }
    void panCamera(float x, float y, float z) { if (camera_) camera_->translate(glm::vec3(x, y, z)); }
    
    // Get current state for web UI
    int getSelectedRover() const { return selectedRover_; }
    bool isFollowMode() const { return camera_ ? camera_->isFollowMode() : false; }
    bool isWireframe() const { return terrainRenderer_ ? terrainRenderer_->isWireframe() : false; }
    std::vector<RoverState> getAllRoverStates() const;
    
    // Get point cloud data for streaming
    std::map<int, std::vector<glm::vec3>> getAllPointClouds() const;
    
    // Get terrain mesh data for streaming
    void getTerrainMesh(std::vector<glm::vec3>& vertices, std::vector<glm::uvec3>& triangles) const;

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
    std::unique_ptr<GridRenderer> gridRenderer_;
    std::unique_ptr<InputHandler> inputHandler_;
    std::unique_ptr<UIManager> uiManager_;
    std::unique_ptr<WebServer> webServer_;  // Port 8080 - Frame streaming
    std::unique_ptr<WebServer> webGLServer_;  // Port 8081 - WebGL data streaming
    std::unique_ptr<WebServer> threeJSServer_;  // Port 8082 - Three.js data streaming

    // UI state
    int selectedRover_;
    uint8_t commandButtonStates_;
    bool enableWebUI_;
    bool debugMode_;
    std::chrono::steady_clock::time_point lastTerrainUpdate_;
    std::chrono::milliseconds terrainUpdateInterval_;
    
    // View options
    bool showTerrain_ = true;
    bool showPointClouds_ = true;
    bool showRovers_ = true;
    
    // Auto-fit on first data
    bool needsInitialFit_ = true;
    
    // Point cloud storage for web API (works in headless mode)
    std::map<int, std::vector<glm::vec3>> pointCloudData_;
    mutable std::mutex pointCloudMutex_;

    // Processing
    void processReceivedPackets();
    void updateVisualization();
    void renderFrame();
    void sendButtonCommands();

    // Window callbacks
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
};

#endif // APPLICATION_H

