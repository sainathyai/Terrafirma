#include "application.h"
#include "../network/packet_parser.h"
#include "../ui/ui_manager.h"
#include <iostream>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/string_cast.hpp>

Application::Application() 
    : window_(nullptr), windowWidth_(1280), windowHeight_(720),
      selectedRover_(1), commandButtonStates_(0) {
}

Application::~Application() {
    shutdown();
}

bool Application::initialize() {
    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Create window
    window_ = glfwCreateWindow(windowWidth_, windowHeight_, "Rover Visualizer", nullptr, nullptr);
    if (!window_) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(window_);
    glfwSetWindowUserPointer(window_, this);
    glfwSetFramebufferSizeCallback(window_, framebufferSizeCallback);
    glfwSwapInterval(1);

    // Initialize renderer
    renderer_ = std::make_unique<Renderer>();
    if (!renderer_->initialize(window_)) {
        return false;
    }

    // Initialize camera
    camera_ = std::make_unique<Camera>();
    camera_->setPosition(glm::vec3(0.0f, 10.0f, 20.0f));
    camera_->setTarget(glm::vec3(0.0f, 0.0f, 0.0f));

    // Initialize input handler
    inputHandler_ = std::make_unique<InputHandler>(window_, camera_.get());
    inputHandler_->setupCallbacks();

    // Initialize UI manager
    uiManager_ = std::make_unique<UIManager>();
    if (!uiManager_->initialize(window_)) {
        std::cerr << "Warning: Failed to initialize UI manager" << std::endl;
    }

    // Initialize rover manager
    roverManager_ = std::make_unique<RoverManager>();
    if (!roverManager_->initialize()) {
        std::cerr << "Warning: Failed to initialize some rover connections" << std::endl;
    }

    // Initialize data receiver
    dataReceiver_ = std::make_unique<DataReceiver>(roverManager_.get());
    if (!dataReceiver_->start()) {
        std::cerr << "Failed to start data receiver" << std::endl;
        return false;
    }

    // Initialize state manager
    stateManager_ = std::make_unique<RoverStateManager>();

    // Initialize chunk reassembler
    chunkReassembler_ = std::make_unique<ChunkReassembler>();

    // Initialize terrain map
    terrainMap_ = std::make_unique<TerrainMap>();

    // Initialize renderers
    roverRenderer_ = std::make_unique<RoverRenderer>();
    if (!roverRenderer_->initialize()) {
        std::cerr << "Failed to initialize rover renderer" << std::endl;
        return false;
    }

    pointCloudRenderer_ = std::make_unique<PointCloudRenderer>();
    if (!pointCloudRenderer_->initialize()) {
        std::cerr << "Failed to initialize point cloud renderer" << std::endl;
        return false;
    }

    terrainRenderer_ = std::make_unique<TerrainRenderer>();
    if (!terrainRenderer_->initialize()) {
        std::cerr << "Failed to initialize terrain renderer" << std::endl;
        return false;
    }

    std::cout << "Application initialized successfully" << std::endl;
    return true;
}

void Application::run() {
    while (!glfwWindowShouldClose(window_)) {
        // Process input
        inputHandler_->processInput();
        
        // Handle keyboard shortcuts for rover selection
        for (int i = 1; i <= 5; ++i) {
            if (glfwGetKey(window_, GLFW_KEY_1 + i - 1) == GLFW_PRESS) {
                selectedRover_ = i;
            }
        }
        
        glfwPollEvents();

        // Process received packets
        processReceivedPackets();

        // Update visualization
        updateVisualization();

        // Update camera follow mode
        if (camera_->isFollowMode()) {
            auto roverState = stateManager_->getState(selectedRover_);
            if (roverState.isValid) {
                // Calculate forward direction from yaw
                float yawRad = glm::radians(roverState.rotation.z);
                glm::vec3 forward(cosf(yawRad), 0.0f, sinf(yawRad));
                camera_->followTarget(roverState.position, forward);
            }
        }

        // Send button commands if changed
        sendButtonCommands();

        // Render frame
        renderFrame();
    }
}

void Application::processReceivedPackets() {
    // Process pose packets
    ReceivedPacket packet;
    while (dataReceiver_->getPoseQueue().tryPop(packet)) {
        PosePacket posePacket;
        if (PacketParser::parsePose(packet.data.data(), packet.data.size(), posePacket)) {
            glm::vec3 position(posePacket.posX, posePacket.posY, posePacket.posZ);
            glm::vec3 rotation(posePacket.rotXdeg, posePacket.rotYdeg, posePacket.rotZdeg);
            stateManager_->updatePose(packet.roverID, position, rotation, posePacket.timestamp);
        }
    }

    // Process LiDAR packets
    while (dataReceiver_->getLidarQueue().tryPop(packet)) {
        LidarPacketHeader header;
        std::vector<LidarPoint> points;
        if (PacketParser::parseLidar(packet.data.data(), packet.data.size(), header, points)) {
            // Add chunk to reassembler
            chunkReassembler_->addChunk(packet.roverID, header, points);

            // Check if complete
            if (chunkReassembler_->isComplete(packet.roverID, header.timestamp)) {
                std::vector<LidarPoint> completeCloud = 
                    chunkReassembler_->getCompleteCloud(packet.roverID, header.timestamp);

                // Convert to PointCloud
                PointCloud cloud(packet.roverID, header.timestamp);
                for (const auto& p : completeCloud) {
                    cloud.addPoint(glm::vec3(p.x, p.y, p.z));
                }

                // Update point cloud renderer
                pointCloudRenderer_->updatePointCloud(packet.roverID, cloud);

                // Add to terrain map
                std::vector<glm::vec3> terrainPoints;
                for (const auto& p : completeCloud) {
                    terrainPoints.emplace_back(p.x, p.y, p.z);
                }
                terrainMap_->addPoints(terrainPoints);
            }
        }
    }

    // Process telemetry packets
    while (dataReceiver_->getTelemQueue().tryPop(packet)) {
        VehicleTelem telem;
        if (PacketParser::parseTelem(packet.data.data(), packet.data.size(), telem)) {
            stateManager_->updateButtons(packet.roverID, telem.buttonStates, telem.timestamp);
        }
    }

    // Cleanup old chunks
    chunkReassembler_->cleanupOldChunks(1.0);
}

void Application::updateVisualization() {
    // Update terrain mesh if needed
    if (terrainMap_->needsUpdate()) {
        terrainMap_->generateMesh();
        terrainRenderer_->updateTerrain(*terrainMap_);
    }
}

void Application::renderFrame() {
    renderer_->beginFrame();
    renderer_->clear(0.1f, 0.1f, 0.1f, 1.0f);

    // Get view and projection matrices
    float aspect = static_cast<float>(windowWidth_) / static_cast<float>(windowHeight_);
    glm::mat4 view = camera_->getViewMatrix();
    glm::mat4 projection = camera_->getProjectionMatrix(aspect);

    // Render terrain
    terrainRenderer_->render(view, projection);

    // Render point clouds
    pointCloudRenderer_->render(view, projection);

    // Render rovers
    auto roverStates = stateManager_->getAllStates();
    roverRenderer_->render(roverStates, view, projection);

    // Render UI
    if (uiManager_) {
        uiManager_->beginFrame();
        
        // Update UI with current state
        auto roverState = stateManager_->getState(selectedRover_);
        uiManager_->renderRoverSelectionPanel(selectedRover_);
        uiManager_->renderStatusPanel(roverState);
        uiManager_->renderCommandPanel(selectedRover_, commandButtonStates_);
        uiManager_->renderCameraControls(camera_.get());
        
        uiManager_->endFrame();
    }

    renderer_->endFrame();
}

void Application::sendButtonCommands() {
    if (!roverManager_) {
        return;
    }
    
    auto* rover = roverManager_->getRover(selectedRover_);
    if (!rover || !rover->isConnected()) {
        return;
    }
    
    // Send command to rover
    rover->getCmdSocket().send(&commandButtonStates_, 1, rover->getCmdPort());
}

void Application::shutdown() {
    if (dataReceiver_) {
        dataReceiver_->stop();
    }
    if (renderer_ && window_) {
        renderer_.reset();
    }
    if (window_) {
        glfwDestroyWindow(window_);
    }
    glfwTerminate();
}

void Application::framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    Application* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (app) {
        app->windowWidth_ = width;
        app->windowHeight_ = height;
        glViewport(0, 0, width, height);
    }
}

