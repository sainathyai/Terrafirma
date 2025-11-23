#include "ui_manager.h"
#include <iostream>

UIManager::UIManager() 
    : window_(nullptr), initialized_(false), selectedRover_(1), buttonStates_(0) {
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
    const char* glsl_version = "#version 330";
    ImGui_ImplOpenGL3_Init(glsl_version);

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
        ImGui::EndMainMenuBar();
    }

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
}

void UIManager::renderRoverSelectionPanel(int& selectedRover) {
    ImGui::Text("Select Rover:");
    ImGui::Separator();

    for (int i = 1; i <= 5; ++i) {
        char label[32];
        snprintf(label, sizeof(label), "Rover %d", i);
        
        bool isSelected = (selectedRover == i);
        if (ImGui::RadioButton(label, isSelected)) {
            selectedRover = i;
        }
    }

    ImGui::Separator();
    ImGui::Text("Keyboard: Press 1-5 to select");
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

    ImGui::Separator();
    ImGui::Text("Controls:");
    ImGui::BulletText("WASD - Move");
    ImGui::BulletText("Mouse drag - Rotate");
    ImGui::BulletText("Scroll - Zoom");
    ImGui::BulletText("R - Reset");
}

void UIManager::shutdown() {
    if (initialized_) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        initialized_ = false;
    }
}

