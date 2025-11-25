#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "../data/rover_state.h"
#include "../renderer/camera.h"
#include <memory>
#include <string>

class UIManager {
public:
    UIManager();
    ~UIManager();

    // Initialize ImGui
    bool initialize(GLFWwindow* window);

    // Begin frame
    void beginFrame();

    // End frame
    void endFrame();

    // Render UI
    void render();

    // UI Panels
    void renderRoverSelectionPanel(int& selectedRover);
    void renderStatusPanel(const RoverState& roverState);
    void renderCommandPanel(int roverID, uint8_t& buttonStates);
    void renderCameraControls(Camera* camera);
    void renderViewOptions(bool& showGrid, bool& showWireframe, bool& showTerrain, bool& showPointClouds, bool& showRovers);
    
    // Debug window with view options
    void renderDebugWindow(int& selectedRover, const RoverState& roverState, 
                          uint8_t& buttonStates, Camera* camera,
                          bool& showGrid, bool& showWireframe, bool& showTerrain,
                          bool& showPointClouds, bool& showRovers);

    // Shutdown
    void shutdown();
    
    // Check if "Fit All" was requested (resets flag after reading)
    bool wasFitAllRequested() { 
        bool val = fitAllRequested_; 
        fitAllRequested_ = false; 
        return val; 
    }

private:
    GLFWwindow* window_;
    bool initialized_;
    int selectedRover_;
    uint8_t buttonStates_;
    bool showDebugWindow_;
    bool showUI_;  // Toggle to show/hide all UI panels
    bool fitAllRequested_;  // Flag to request "fit all rovers" camera reset
    
    // Get appropriate GLSL version for current renderer
    std::string getGLSLVersion();
};

#endif // UI_MANAGER_H

