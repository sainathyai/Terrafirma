#include "ui_manager.h"
#include <iostream>
#include <cstring>
#include <cstdio>
#ifdef USE_GLAD
#include <glad/glad.h>
#endif

UIManager::UIManager() 
    : window_(nullptr), initialized_(false), selectedRover_(1), buttonStates_(0), 
      showDebugWindow_(false), showUI_(true), fitAllRequested_(false) {
}

std::string UIManager::getGLSLVersion() {
    // Detect maximum GLSL version supported
    // Mesa software renderer (llvmpipe) supports up to 4.50
    // Hardware drivers typically support 4.60
    
    // Check if renderer is Mesa software
    const char* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    bool isMesaSoftware = renderer && (strstr(renderer, "llvmpipe") != nullptr || 
                                        strstr(renderer, "softpipe") != nullptr);
    
    // Get GLSL version
    int glslMajor = 0, glslMinor = 0;
    const char* glslVersion = reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION));
    if (glslVersion) {
        sscanf(glslVersion, "%d.%d", &glslMajor, &glslMinor);
    }
    
    // Determine target version
    int targetMajor = 4, targetMinor = 50; // Default to 4.50 for compatibility
    if (!isMesaSoftware && glslMajor >= 4 && glslMinor >= 60) {
        targetMajor = 4;
        targetMinor = 60; // Use 4.60 if hardware supports it
    } else if (glslMajor >= 4 && glslMinor >= 50) {
        targetMajor = 4;
        targetMinor = 50; // Use 4.50 for Mesa software
    } else {
        targetMajor = 3;
        targetMinor = 30; // Fallback to 3.30
    }
    
    char versionStr[32];
    snprintf(versionStr, sizeof(versionStr), "#version %d%d", targetMajor, targetMinor);
    return std::string(versionStr);
}

UIManager::~UIManager() {
    shutdown();
}

bool UIManager::initialize(GLFWwindow* window) {
    window_ = window;

    // Setup ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Setup style
    ImGui::StyleColorsDark();

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    std::string glsl_version = getGLSLVersion();
    ImGui_ImplOpenGL3_Init(glsl_version.c_str());

    initialized_ = true;
    return true;
}

void UIManager::beginFrame() {
    if (!initialized_) {
        return;
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void UIManager::endFrame() {
    if (!initialized_) {
        return;
    }
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void UIManager::render() {
    if (!initialized_) {
        return;
    }

    // Main menu bar
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Exit", "ESC")) {
                glfwSetWindowShouldClose(window_, true);
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View")) {
            if (ImGui::MenuItem("Show UI Panels", nullptr, &showUI_)) {
                // Toggle handled by ImGui
            }
            if (ImGui::MenuItem("Show Debug Window", nullptr, &showDebugWindow_)) {
                // Toggle handled by ImGui
            }
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }

    // Only render UI panels if showUI_ is true
    if (showUI_) {
        // Rover selection panel
        ImGui::Begin("Rover Selection", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        renderRoverSelectionPanel(selectedRover_);
        ImGui::End();

        // Status panel
        ImGui::Begin("Rover Status", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        // Status will be updated from application
        ImGui::End();

        // Command panel
        ImGui::Begin("Rover Commands", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        renderCommandPanel(selectedRover_, buttonStates_);
        ImGui::End();

        // Camera controls
        ImGui::Begin("Camera Controls", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        // Camera controls will be updated from application
        ImGui::End();
    } else {
        // Show a small button to restore UI when minimized
        ImGui::SetNextWindowPos(ImVec2(10, 30), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(150, 30), ImGuiCond_FirstUseEver);
        ImGui::Begin("UI Controls", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize);
        if (ImGui::Button("Show UI Panels")) {
            showUI_ = true;
        }
        ImGui::End();
    }
}

void UIManager::renderRoverSelectionPanel(int& selectedRover) {
    ImGui::Text("Rover Selection & Commands");
    ImGui::Separator();
    
    // Rover selection dropdown
    const char* roverItems[] = { "Rover 1", "Rover 2", "Rover 3", "Rover 4", "Rover 5" };
    int currentItem = selectedRover - 1;
    if (ImGui::Combo("Select Rover", &currentItem, roverItems, IM_ARRAYSIZE(roverItems))) {
        selectedRover = currentItem + 1;
    }
    
    ImGui::Separator();
    ImGui::Text("Button Commands:");
    
    // Button command checkboxes
    uint8_t buttonMask = 1;
    for (int i = 0; i < 4; ++i) {
        char label[32];
        snprintf(label, sizeof(label), "Button %d", i);
        
        bool isPressed = ((buttonStates_ & buttonMask) != 0);
        if (ImGui::Checkbox(label, &isPressed)) {
            if (isPressed) {
                buttonStates_ |= buttonMask;
            } else {
                buttonStates_ &= ~buttonMask;
            }
        }
        buttonMask <<= 1;
    }
    
    // Update selectedRover_ if changed
    if (selectedRover_ != selectedRover) {
        selectedRover_ = selectedRover;
    }

    ImGui::Separator();
    ImGui::Text("Keyboard: Press 1-5 to select rover");
}

void UIManager::renderStatusPanel(const RoverState& roverState) {
    if (!roverState.isValid) {
        ImGui::Text("No data available");
        return;
    }

    ImGui::Text("Rover ID: %d", roverState.roverID);
    ImGui::Separator();

    ImGui::Text("Position:");
    ImGui::Text("  X: %.2f", roverState.position.x);
    ImGui::Text("  Y: %.2f", roverState.position.y);
    ImGui::Text("  Z: %.2f", roverState.position.z);

    ImGui::Separator();
    ImGui::Text("Orientation:");
    ImGui::Text("  Roll:  %.2f°", roverState.rotation.x);
    ImGui::Text("  Pitch: %.2f°", roverState.rotation.y);
    ImGui::Text("  Yaw:   %.2f°", roverState.rotation.z);

    ImGui::Separator();
    ImGui::Text("Button States:");
    for (int i = 0; i < 4; ++i) {
        bool state = (roverState.buttonStates & (1 << i)) != 0;
        ImGui::Text("  Button %d: %s", i, state ? "ON" : "OFF");
    }
}

void UIManager::renderCommandPanel(int roverID, uint8_t& buttonStates) {
    ImGui::Text("Rover %d Commands", roverID);
    ImGui::Separator();

    for (int i = 0; i < 4; ++i) {
        bool state = (buttonStates & (1 << i)) != 0;
        char label[32];
        snprintf(label, sizeof(label), "Button %d", i);
        
        if (ImGui::Checkbox(label, &state)) {
            if (state) {
                buttonStates |= (1 << i);
            } else {
                buttonStates &= ~(1 << i);
            }
        }
    }

    ImGui::Separator();
    if (ImGui::Button("Send Commands")) {
        // Commands will be sent by application
        ImGui::SameLine();
        ImGui::Text("Sent!");
    }
}

void UIManager::renderCameraControls(Camera* camera) {
    if (!camera) {
        return;
    }

    ImGui::Text("Camera Controls");
    ImGui::Separator();

    bool followMode = camera->isFollowMode();
    if (ImGui::Checkbox("Follow Mode", &followMode)) {
        camera->setFollowMode(followMode);
    }

    if (ImGui::Button("Reset Camera")) {
        camera->reset();
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Fit All Rovers")) {
        fitAllRequested_ = true;
    }

    ImGui::Separator();
    ImGui::Text("Controls:");
    ImGui::BulletText("WASD - Move");
    ImGui::BulletText("Mouse drag - Rotate");
    ImGui::BulletText("Scroll - Zoom");
    ImGui::BulletText("R - Reset");
    ImGui::BulletText("F - Fit All Rovers");
    ImGui::BulletText("G - Toggle Grid");
    ImGui::BulletText("T - Toggle Wireframe");
}

void UIManager::renderViewOptions(bool& showGrid, bool& showWireframe, bool& showTerrain, bool& showPointClouds, bool& showRovers) {
    ImGui::Text("View Options");
    ImGui::Separator();
    
    ImGui::Checkbox("Show Grid (G)", &showGrid);
    ImGui::Checkbox("Show Terrain", &showTerrain);
    ImGui::Checkbox("Show Point Clouds", &showPointClouds);
    ImGui::Checkbox("Show Rovers", &showRovers);
    
    if (showTerrain) {
        ImGui::Indent();
        ImGui::Checkbox("Wireframe (T)", &showWireframe);
        ImGui::Unindent();
    }
}

void UIManager::renderDebugWindow(int& selectedRover, const RoverState& roverState, 
                                  uint8_t& buttonStates, Camera* camera,
                                  bool& showGrid, bool& showWireframe, bool& showTerrain,
                                  bool& showPointClouds, bool& showRovers) {
    if (!showDebugWindow_) {
        return;
    }
    
    ImGui::Begin("Debug", &showDebugWindow_);
    renderRoverSelectionPanel(selectedRover);
    ImGui::Separator();
    renderStatusPanel(roverState);
    ImGui::Separator();
    renderCommandPanel(selectedRover, buttonStates);
    ImGui::Separator();
    renderCameraControls(camera);
    ImGui::Separator();
    renderViewOptions(showGrid, showWireframe, showTerrain, showPointClouds, showRovers);
    ImGui::End();
}

void UIManager::shutdown() {
    if (initialized_) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        initialized_ = false;
    }
}

