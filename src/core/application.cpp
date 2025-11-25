#include "application.h"
#include "../network/packet_parser.h"
#include "../ui/ui_manager.h"
#include "../renderer/grid_renderer.h"
#include "../web/web_server.h"
#include <iostream>
#include <thread>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/string_cast.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <limits>

Application::Application() 
    : window_(nullptr), windowWidth_(1280), windowHeight_(720),
      selectedRover_(1), commandButtonStates_(0), enableWebUI_(false), debugMode_(false),
      lastTerrainUpdate_(std::chrono::steady_clock::time_point::min()),
      terrainUpdateInterval_(std::chrono::seconds(10)) {
}

Application::~Application() {
    shutdown();
}

bool Application::initialize() {
    // Try to initialize GLFW (required for OpenGL context)
    // If it fails, we'll try to continue with web server only
    bool glfwInitialized = false;
    
    if (glfwInit()) {
        // Try multiple OpenGL versions with fallback
        // Some X servers (VcXsrv, older WSLg) may not support higher versions
        struct GLVersion { int major; int minor; const char* name; };
        GLVersion versions[] = {
            {4, 5, "4.5"},
            {4, 3, "4.3"},
            {4, 1, "4.1"},
            {3, 3, "3.3"},
            {3, 2, "3.2"}
        };
        
        for (const auto& ver : versions) {
            glfwDefaultWindowHints();
            glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, ver.major);
            glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, ver.minor);
            glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
            glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
            
            window_ = glfwCreateWindow(windowWidth_, windowHeight_, "Rover Visualizer", nullptr, nullptr);
            if (window_) {
                std::cout << "Created OpenGL " << ver.name << " Core context" << std::endl;
                break;
            }
            std::cerr << "OpenGL " << ver.name << " failed, trying lower version..." << std::endl;
        }
        
        if (window_) {
            glfwInitialized = true;
            glfwMakeContextCurrent(window_);
            glfwSetWindowUserPointer(window_, this);
            glfwSetFramebufferSizeCallback(window_, framebufferSizeCallback);
            glfwSwapInterval(1);
            
            // Initialize renderer immediately after window creation
            renderer_ = std::make_unique<Renderer>();
            if (!renderer_->initialize(window_)) {
                glfwTerminate();
                return false;
            }
        } else {
            const char* description;
            int code = glfwGetError(&description);
            std::cerr << "Warning: Failed to create GLFW window with any OpenGL version" << std::endl;
            if (description) {
                std::cerr << "GLFW Error " << code << ": " << description << std::endl;
            }
            std::cerr << "DISPLAY=" << (getenv("DISPLAY") ? getenv("DISPLAY") : "not set") << std::endl;
            glfwTerminate();
            glfwInitialized = false;
        }
    } else {
        const char* description;
        int code = glfwGetError(&description);
        std::cerr << "Warning: Failed to initialize GLFW" << std::endl;
        if (description) {
            std::cerr << "GLFW Error " << code << ": " << description << std::endl;
        }
        std::cerr << "DISPLAY=" << (getenv("DISPLAY") ? getenv("DISPLAY") : "not set") << std::endl;
        glfwInitialized = false;
    }
    
    // If GLFW failed, we can't do OpenGL rendering, but web servers can still start
    if (!glfwInitialized) {
        std::cerr << "Note: Running in headless mode (no OpenGL rendering)" << std::endl;
        std::cerr << "Web UIs will be available but may not show frames until display is available." << std::endl;
        
        // Start all web servers (they can serve data even without OpenGL rendering)
        webServer_ = std::make_unique<WebServer>(8080, this);
        if (webServer_->start()) {
            std::cout << "Frame streaming UI available at http://localhost:8080 (headless mode)" << std::endl;
            enableWebUI_ = true;
        } else {
            std::cerr << "Warning: Failed to start frame streaming server" << std::endl;
        }
        
        // Initialize WebGL data streaming server (port 8081)
        webGLServer_ = std::make_unique<WebServer>(8081, this);
        if (webGLServer_->start()) {
            std::cout << "WebGL data streaming UI available at http://localhost:8081 (headless mode)" << std::endl;
        } else {
            std::cerr << "Warning: Failed to start WebGL data streaming server" << std::endl;
        }
        
        // Initialize Three.js data streaming server (port 8082)
        threeJSServer_ = std::make_unique<WebServer>(8082, this);
        if (threeJSServer_->start()) {
            std::cout << "Three.js data streaming UI available at http://localhost:8082 (headless mode)" << std::endl;
        } else {
            std::cerr << "Warning: Failed to start Three.js data streaming server" << std::endl;
        }
        
        // Initialize state manager and terrain map for data streaming
        stateManager_ = std::make_unique<RoverStateManager>();
        chunkReassembler_ = std::make_unique<ChunkReassembler>();
        terrainMap_ = std::make_unique<TerrainMap>();
        
        // Initialize rover manager for data reception in headless mode
        roverManager_ = std::make_unique<RoverManager>();
        roverManager_->initialize();
        
        // Initialize data receiver in headless mode
        dataReceiver_ = std::make_unique<DataReceiver>(roverManager_.get());
        if (!dataReceiver_->start()) {
            std::cerr << "Warning: Failed to start data receiver in headless mode" << std::endl;
        }
        
        // Successfully initialized in headless mode - keep running
        std::cout << "Running in headless mode (web servers only)" << std::endl;
        return true;
    }

    // Renderer is already initialized above if we got here

    // Initialize camera with top-down view to show all 5 rovers
    camera_ = std::make_unique<Camera>();
    camera_->reset();  // Uses top-down view with proper distance to see all rovers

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
    if (!pointCloudRenderer_->initialize(&renderer_->getCapabilities())) {
        std::cerr << "Failed to initialize point cloud renderer" << std::endl;
        return false;
    }

    terrainRenderer_ = std::make_unique<TerrainRenderer>();
    if (!terrainRenderer_->initialize()) {
        std::cerr << "Failed to initialize terrain renderer" << std::endl;
        return false;
    }

    // Initialize grid renderer (reference grid on ground plane)
    gridRenderer_ = std::make_unique<GridRenderer>();
    if (!gridRenderer_->initialize()) {
        std::cerr << "Warning: Failed to initialize grid renderer" << std::endl;
        // Non-fatal, continue without grid
    }

    // Initialize web server for frame streaming (port 8080)
    webServer_ = std::make_unique<WebServer>(8080, this);
    if (webServer_->start()) {
        std::cout << "Frame streaming UI available at http://localhost:8080" << std::endl;
        enableWebUI_ = true;
    } else {
        std::cerr << "Warning: Failed to start frame streaming server" << std::endl;
        enableWebUI_ = false;
    }
    
    // Initialize WebGL data streaming server (port 8081)
    webGLServer_ = std::make_unique<WebServer>(8081, this);
    if (webGLServer_->start()) {
        std::cout << "WebGL data streaming UI available at http://localhost:8081" << std::endl;
    } else {
        std::cerr << "Warning: Failed to start WebGL data streaming server" << std::endl;
    }
    
    // Initialize Three.js data streaming server (port 8082)
    threeJSServer_ = std::make_unique<WebServer>(8082, this);
    if (threeJSServer_->start()) {
        std::cout << "Three.js data streaming UI available at http://localhost:8082" << std::endl;
    } else {
        std::cerr << "Warning: Failed to start Three.js data streaming server" << std::endl;
    }

    // Set initial camera to fit all content (same as F key)
    // Falls back to default reset if no content yet
    resetCamera();

    std::cout << "Application initialized successfully" << std::endl;
    return true;
}

void Application::run() {
    // Headless mode - no window, just process data for web servers
    if (!window_) {
        std::cout << "Running in headless mode - press Ctrl+C to exit" << std::endl;
        while (true) {
            // Process received packets
            processReceivedPackets();
            
            // Update visualization (terrain generation)
            updateVisualization();
            
            // Sleep to avoid busy loop (10ms = ~100Hz processing)
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return;
    }
    
    // Normal mode with window
    while (!glfwWindowShouldClose(window_)) {
        // Process input
        inputHandler_->processInput();
        
        // Handle keyboard shortcuts for rover selection
        for (int i = 1; i <= 5; ++i) {
            if (glfwGetKey(window_, GLFW_KEY_1 + i - 1) == GLFW_PRESS) {
                selectedRover_ = i;
            }
        }
        
        // Toggle grid (G key) - with debounce
        static bool gKeyWasPressed = false;
        if (glfwGetKey(window_, GLFW_KEY_G) == GLFW_PRESS) {
            if (!gKeyWasPressed && gridRenderer_) {
                gridRenderer_->setVisible(!gridRenderer_->isVisible());
            }
            gKeyWasPressed = true;
        } else {
            gKeyWasPressed = false;
        }
        
        // Toggle wireframe (T key) - with debounce
        static bool tKeyWasPressed = false;
        if (glfwGetKey(window_, GLFW_KEY_T) == GLFW_PRESS) {
            if (!tKeyWasPressed && terrainRenderer_) {
                terrainRenderer_->setWireframe(!terrainRenderer_->isWireframe());
            }
            tKeyWasPressed = true;
        } else {
            tKeyWasPressed = false;
        }
        
        // Fit all / zoom to show all rovers (F key) - with debounce
        static bool fKeyWasPressed = false;
        if (glfwGetKey(window_, GLFW_KEY_F) == GLFW_PRESS) {
            if (!fKeyWasPressed) {
                std::cout << "F key pressed - Fitting all rovers in view..." << std::endl;
                resetCamera();  // Fits camera to show all rovers and content
            }
            fKeyWasPressed = true;
        } else {
            fKeyWasPressed = false;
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
    if (!dataReceiver_) {
        return;
    }
    
    static int frameCount = 0;
    static int poseCount = 0;
    static int lidarCount = 0;
    static int telemCount = 0;
    
    // Process pose packets
    ReceivedPacket packet;
    int posePackets = 0;
    while (dataReceiver_->getPoseQueue().tryPop(packet)) {
        posePackets++;
        PosePacket posePacket;
        if (PacketParser::parsePose(packet.data.data(), packet.data.size(), posePacket)) {
            glm::vec3 position(posePacket.posX, posePacket.posY, posePacket.posZ);
            glm::vec3 rotation(posePacket.rotXdeg, posePacket.rotYdeg, posePacket.rotZdeg);
            stateManager_->updatePose(packet.roverID, position, rotation, posePacket.timestamp);
        }
    }
    poseCount += posePackets;

    // Process LiDAR packets
    int lidarPackets = 0;
    while (dataReceiver_->getLidarQueue().tryPop(packet)) {
        lidarPackets++;
        LidarPacketHeader header;
        std::vector<LidarPoint> points;
        if (PacketParser::parseLidar(packet.data.data(), packet.data.size(), header, points)) {
            // Add chunk to reassembler
            chunkReassembler_->addChunk(packet.roverID, header, points);

            // Check if complete
            if (chunkReassembler_->isComplete(packet.roverID, header.timestamp)) {
                std::vector<LidarPoint> completeCloud = 
                    chunkReassembler_->getCompleteCloud(packet.roverID, header.timestamp);

                // Convert to PointCloud with Y inverted (LiDAR Y down -> OpenGL Y up)
                PointCloud cloud(packet.roverID, header.timestamp);
                for (const auto& p : completeCloud) {
                    cloud.addPoint(glm::vec3(p.x, -p.y, p.z));  // Invert Y
                }

                // Update point cloud renderer (if available - not in headless mode)
                if (pointCloudRenderer_) {
                    pointCloudRenderer_->updatePointCloud(packet.roverID, cloud);
                }
                
                // Store point cloud data for web API (works in headless mode)
                {
                    std::lock_guard<std::mutex> lock(pointCloudMutex_);
                    std::vector<glm::vec3> points;
                    for (const auto& p : completeCloud) {
                        points.emplace_back(p.x, -p.y, p.z);  // Invert Y
                    }
                    pointCloudData_[packet.roverID] = std::move(points);
                }

                // Add to terrain map (Y already inverted in terrain_map.cpp)
                std::vector<glm::vec3> terrainPoints;
                for (const auto& p : completeCloud) {
                    terrainPoints.emplace_back(p.x, p.y, p.z);  // Original Y, terrain map inverts
                }
                terrainMap_->addPoints(terrainPoints);
            }
        }
    }
    lidarCount += lidarPackets;

    // Process telemetry packets
    int telemPackets = 0;
    while (dataReceiver_->getTelemQueue().tryPop(packet)) {
        telemPackets++;
        VehicleTelem telem;
        if (PacketParser::parseTelem(packet.data.data(), packet.data.size(), telem)) {
            stateManager_->updateButtons(packet.roverID, telem.buttonStates, telem.timestamp);
        }
    }
    telemCount += telemPackets;

    // Cleanup old chunks
    chunkReassembler_->cleanupOldChunks(1.0);
    
    // Auto-fit camera on first valid rover data
    if (needsInitialFit_ && posePackets > 0 && stateManager_) {
        // Check if we have at least one valid rover
        bool hasValidRover = false;
        for (int i = 1; i <= 5; i++) {
            auto state = stateManager_->getState(i);
            if (state.isValid) {
                hasValidRover = true;
                break;
            }
        }
        if (hasValidRover) {
            std::cout << "Auto-fitting camera to show all rovers..." << std::endl;
            resetCamera();
            needsInitialFit_ = false;
        }
    }
    
    // Debug output every 60 frames (~1 second at 60fps)
    frameCount++;
    if (debugMode_ && frameCount % 60 == 0) {
        std::cout << "[DEBUG] Stats - Frames: " << frameCount 
                  << " | Pose: " << poseCount 
                  << " | LiDAR: " << lidarCount << std::endl;
        std::cout << "[DEBUG] Active rovers: ";
        for (int i = 1; i <= 5; i++) {
            auto state = stateManager_->getState(i);
            if (state.isValid) {
                std::cout << i << " ";
            }
        }
        std::cout << std::endl;
    }
}

void Application::updateVisualization() {
    // Update terrain mesh at a throttled cadence to avoid expensive recalculations
    // Regenerate periodically when there's new data
    if (terrainMap_ && terrainMap_->getPointCount() > 0) {
        auto now = std::chrono::steady_clock::now();
        
        // First run: lastTerrainUpdate_ is time_point::min(), force generation
        // Subsequent runs: check if enough time has passed (every 2 seconds)
        bool isFirstRun = (lastTerrainUpdate_ == std::chrono::steady_clock::time_point::min());
        bool intervalElapsed = false;
        bool hasNewData = terrainMap_->needsUpdate();
        
        if (!isFirstRun) {
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastTerrainUpdate_);
            intervalElapsed = (elapsed >= std::chrono::milliseconds(2000));  // Update every 2 seconds
        }
        
        if ((isFirstRun || intervalElapsed) && hasNewData) {
            size_t pointCount = terrainMap_->getPointCount();
            terrainMap_->generateMesh();
            size_t vertexCount = terrainMap_->getVertexCount();
            size_t triangleCount = terrainMap_->getTriangles().size();
            
            if (debugMode_) {
                std::cout << "[TERRAIN] Generated mesh: " << pointCount << " points -> " 
                          << vertexCount << " vertices, " << triangleCount << " triangles" << std::endl;
            }
            
            if (terrainRenderer_) {
                terrainRenderer_->updateTerrain(*terrainMap_);
            }
            lastTerrainUpdate_ = now;
        }
    }
}

void Application::renderFrame() {
    // Skip rendering if window is minimized or has invalid size
    if (windowWidth_ <= 0 || windowHeight_ <= 0) {
        return;
    }
    
    renderer_->beginFrame();
    renderer_->clear(0.1f, 0.1f, 0.1f, 1.0f);

    // Get view and projection matrices
    float aspect = static_cast<float>(windowWidth_) / static_cast<float>(windowHeight_);
    glm::mat4 view = camera_->getViewMatrix();
    glm::mat4 projection = camera_->getProjectionMatrix(aspect);

    // Render opaque objects first (with depth testing)
    
    // Render terrain (if enabled) - opaque, render first
    if (showTerrain_ && terrainRenderer_) {
        terrainRenderer_->render(view, projection);
    }

    // Render point clouds (if enabled)
    if (showPointClouds_ && pointCloudRenderer_) {
        pointCloudRenderer_->render(view, projection);
    }
    
    // Render transparent objects last
    
    // Render reference grid (transparent, render last)
    if (gridRenderer_) {
        gridRenderer_->render(view, projection);
    }

    // Render rovers (if enabled)
    if (showRovers_) {
        auto roverStates = stateManager_->getAllStates();
        roverRenderer_->render(roverStates, view, projection);
    }

    // Render UI
    if (uiManager_) {
        uiManager_->beginFrame();
        
        // Render main UI panels
        uiManager_->render();
        
        // Render debug window if enabled (it can be closed via the X button)
        auto roverState = stateManager_->getState(selectedRover_);
        int selectedRover = selectedRover_;
        uint8_t buttonStates = commandButtonStates_;
        bool showGrid = gridRenderer_ ? gridRenderer_->isVisible() : false;
        bool showWireframe = terrainRenderer_ ? terrainRenderer_->isWireframe() : false;
        uiManager_->renderDebugWindow(selectedRover, roverState, buttonStates, camera_.get(), 
                                      showGrid, showWireframe, showTerrain_, showPointClouds_, showRovers_);
        selectedRover_ = selectedRover;
        commandButtonStates_ = buttonStates;
        // Apply view option changes
        if (gridRenderer_) gridRenderer_->setVisible(showGrid);
        if (terrainRenderer_) terrainRenderer_->setWireframe(showWireframe);
        
        // Check if "Fit All" button was clicked
        if (uiManager_->wasFitAllRequested()) {
            resetCamera();
        }
        
        uiManager_->endFrame();
    }

    renderer_->endFrame();
    
    // Update web server with current frame if enabled
    if (enableWebUI_ && webServer_) {
        static int frameUpdateCount = 0;
        frameUpdateCount++;
        
        // Read framebuffer and send to web server
        std::vector<uint8_t> pixels(windowWidth_ * windowHeight_ * 3);
        glReadPixels(0, 0, windowWidth_, windowHeight_, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        
        // Check for OpenGL errors
        GLenum error = glGetError();
        if (error != GL_NO_ERROR && debugMode_) {
            std::cerr << "[DEBUG] OpenGL error during glReadPixels: " << error << std::endl;
        }
        
        // Flip vertically (OpenGL reads bottom-to-top)
        std::vector<uint8_t> flippedPixels(windowWidth_ * windowHeight_ * 3);
        for (int y = 0; y < windowHeight_; ++y) {
            int srcY = windowHeight_ - 1 - y;
            memcpy(&flippedPixels[y * windowWidth_ * 3], 
                   &pixels[srcY * windowWidth_ * 3], 
                   windowWidth_ * 3);
        }
        
        webServer_->updateFrame(flippedPixels, windowWidth_, windowHeight_);
        
    }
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

void Application::setButtonCommand(int roverId, int buttonId, bool state) {
    if (roverId < 1 || roverId > 5 || buttonId < 0 || buttonId >= 4) {
        return;
    }
    
    // If this is for the selected rover, update the command states
    if (roverId == selectedRover_) {
        if (state) {
            commandButtonStates_ |= (1 << buttonId);
        } else {
            commandButtonStates_ &= ~(1 << buttonId);
        }
    }
    
    // Send command immediately to the specified rover
    auto* rover = roverManager_->getRover(roverId);
    if (rover && rover->isConnected()) {
        uint8_t buttonStates = 0;
        if (roverId == selectedRover_) {
            buttonStates = commandButtonStates_;
        } else {
            // For other rovers, we'd need to track their states separately
            // For now, just set the single button
            if (state) {
                buttonStates = (1 << buttonId);
            }
        }
        rover->getCmdSocket().send(&buttonStates, 1, rover->getCmdPort());
    }
}

std::vector<RoverState> Application::getAllRoverStates() const {
    if (!stateManager_) {
        return std::vector<RoverState>();
    }
    return stateManager_->getAllStates();
}

std::map<int, std::vector<glm::vec3>> Application::getAllPointClouds() const {
    if (!pointCloudRenderer_) {
        return std::map<int, std::vector<glm::vec3>>();
    }
    return pointCloudRenderer_->getAllPointClouds();
}

void Application::getTerrainMesh(std::vector<glm::vec3>& vertices, std::vector<glm::uvec3>& triangles) const {
    vertices.clear();
    triangles.clear();
    if (!terrainMap_) {
        return;
    }
    
    // If mesh is empty but we have points, generate it now (for web API calls)
    if (terrainMap_->getVertexCount() == 0 && terrainMap_->getPointCount() > 0) {
        // const_cast needed because generateMesh modifies internal state
        // This is safe because we're just ensuring the mesh is generated
        const_cast<TerrainMap*>(terrainMap_.get())->generateMesh();
    }
    
    vertices = terrainMap_->getVertices();
    triangles = terrainMap_->getTriangles();
}

void Application::resetCamera() {
    if (!camera_) {
        return;
    }
    
    // Calculate bounding box of all visible content
    glm::vec3 minBounds(std::numeric_limits<float>::max());
    glm::vec3 maxBounds(std::numeric_limits<float>::lowest());
    bool hasContent = false;
    
    // Include all rover positions
    if (stateManager_) {
        auto allStates = stateManager_->getAllStates();
        for (const auto& state : allStates) {
            if (state.isValid) {
                // Include rover bounding box (approximate size: 2x1x1.5 units)
                float roverSize = 1.0f; // Half-size for bounding box
                minBounds.x = std::min(minBounds.x, state.position.x - roverSize);
                minBounds.y = std::min(minBounds.y, state.position.y - roverSize);
                minBounds.z = std::min(minBounds.z, state.position.z - roverSize);
                maxBounds.x = std::max(maxBounds.x, state.position.x + roverSize);
                maxBounds.y = std::max(maxBounds.y, state.position.y + roverSize);
                maxBounds.z = std::max(maxBounds.z, state.position.z + roverSize);
                hasContent = true;
            }
        }
    }
    
    // Include point cloud bounds
    if (pointCloudRenderer_) {
        glm::vec3 pcMin, pcMax;
        pointCloudRenderer_->getBounds(pcMin, pcMax);
        // Check if point cloud has valid bounds (not default)
        if (pcMin.x < std::numeric_limits<float>::max() - 1000.0f) {
            minBounds.x = std::min(minBounds.x, pcMin.x);
            minBounds.y = std::min(minBounds.y, pcMin.y);
            minBounds.z = std::min(minBounds.z, pcMin.z);
            maxBounds.x = std::max(maxBounds.x, pcMax.x);
            maxBounds.y = std::max(maxBounds.y, pcMax.y);
            maxBounds.z = std::max(maxBounds.z, pcMax.z);
            hasContent = true;
        }
    }
    
    // Include terrain bounds if available
    if (terrainMap_ && terrainMap_->getVertexCount() > 0) {
        const auto& vertices = terrainMap_->getVertices();
        for (const auto& v : vertices) {
            minBounds.x = std::min(minBounds.x, v.x);
            minBounds.y = std::min(minBounds.y, v.y);
            minBounds.z = std::min(minBounds.z, v.z);
            maxBounds.x = std::max(maxBounds.x, v.x);
            maxBounds.y = std::max(maxBounds.y, v.y);
            maxBounds.z = std::max(maxBounds.z, v.z);
            hasContent = true;
        }
    }
    
    if (!hasContent) {
        // No content yet, use default reset
        std::cout << "No content found, using default camera reset" << std::endl;
        camera_->reset();
        return;
    }
    
    std::cout << "Fitting camera to bounds: min(" << minBounds.x << "," << minBounds.y << "," << minBounds.z 
              << ") max(" << maxBounds.x << "," << maxBounds.y << "," << maxBounds.z << ")" << std::endl;
    
    // Calculate center and size of bounding box
    glm::vec3 center = (minBounds + maxBounds) * 0.5f;
    glm::vec3 size = maxBounds - minBounds;
    
    // Ensure minimum size to avoid division by zero or too small views
    float maxSize = std::max({size.x, size.y, size.z, 1.0f});
    
    // Calculate camera distance to fit everything in view
    float fov = camera_->getFOV();
    float aspect = (windowHeight_ > 0) ? static_cast<float>(windowWidth_) / static_cast<float>(windowHeight_) : 1.0f;
    
    // Calculate distance needed to fit the bounding box
    float fovRad = glm::radians(fov);
    float horizontalFov = 2.0f * atanf(tanf(fovRad * 0.5f) * aspect);
    
    // Calculate the diagonal size of the bounding box (for 3D perspective)
    float diagonal = glm::length(size);
    
    // Calculate distance needed for horizontal fit
    float distX = (size.x * 0.5f) / tanf(horizontalFov * 0.5f);
    // Calculate distance needed for vertical fit
    float distY = (size.y * 0.5f) / tanf(fovRad * 0.5f);
    // Calculate distance needed for depth fit (for 3D perspective)
    float distZ = (size.z * 0.5f) / tanf(fovRad * 0.5f);
    
    // Use the maximum distance to ensure everything fits in all dimensions
    float distance = std::max({distX, distY, distZ, diagonal * 0.7f});
    
    // Add padding (30% extra) to ensure everything is comfortably visible
    distance *= 1.3f;
    
    // Ensure minimum distance for very small scenes
    distance = std::max(distance, maxSize * 1.5f);
    
    // Position camera for top-down view to show all rovers
    float pitchAngle = 89.0f;  // Camera ABOVE target, looking DOWN (top view)
    float yawAngle = 0.0f;     // Looking along X axis
    
    // Set up vector for top-down view (so "forward" on screen is -Z)
    camera_->setUp(glm::vec3(0.0f, 0.0f, -1.0f));
    
    // Set target first
    camera_->setTarget(center);
    
    // Set distance and angles to position camera correctly
    camera_->setDistance(distance);
    camera_->setAngles(yawAngle, pitchAngle);
    
    // Disable follow mode
    camera_->setFollowMode(false);
}

void Application::shutdown() {
    if (webServer_) {
        webServer_->stop();
    }
    if (webGLServer_) {
        webGLServer_->stop();
    }
    if (threeJSServer_) {
        threeJSServer_->stop();
    }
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
    if (app && width > 0 && height > 0) {
        app->windowWidth_ = width;
        app->windowHeight_ = height;
        glViewport(0, 0, width, height);
    }
}

