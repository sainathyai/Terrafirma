#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>
#include "../data/rover_state.h"
#include "../renderer/camera.h"
#include <memory>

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

    // Shutdown
    void shutdown();

private:
    GLFWwindow* window_;
    bool initialized_;
    int selectedRover_;
    uint8_t buttonStates_;
};

#endif // UI_MANAGER_H

