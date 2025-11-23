# Implementation Plan
## 3D Visualization & Command System for Autonomous Rovers

**Project:** LiDAR Challenge - TerraFirma  
**Version:** 1.0  
**Date:** 2024

---

## Phase 1: Project Setup & Foundation (Days 1-2)

### 1.1 Technology Stack Selection
**Tasks:**
- [ ] Evaluate 3D graphics libraries (OpenGL, Qt3D, VTK, ImGui+OpenGL)
- [ ] Choose networking library (native sockets vs. framework)
- [ ] Select build system (CMake, Makefile, or framework-specific)
- [ ] Decide on programming language (C++, Python, or hybrid)

**Recommendation:** 
- **C++** with **OpenGL** + **GLFW** for windowing + **Dear ImGui** for UI
- Alternative: **Qt** with Qt3D for integrated solution
- Alternative: **Python** with **VTK** or **PyQt** for rapid prototyping

**Deliverables:**
- Technology stack decision document
- Development environment setup
- Basic project structure

### 1.2 Development Environment Setup
**Tasks:**
- [ ] Set up Linux development environment (Ubuntu 22.04)
- [ ] Install required libraries and dependencies
- [ ] Configure build system
- [ ] Set up version control (Git)
- [ ] Create project directory structure

**Project Structure:**
```
project/
├── src/
│   ├── main.cpp
│   ├── network/
│   │   ├── udp_receiver.h/cpp
│   │   ├── udp_sender.h/cpp
│   │   └── packet_parser.h/cpp
│   ├── visualization/
│   │   ├── renderer.h/cpp
│   │   ├── camera.h/cpp
│   │   ├── rover_model.h/cpp
│   │   └── terrain_map.h/cpp
│   ├── data/
│   │   ├── rover_state.h/cpp
│   │   ├── point_cloud.h/cpp
│   │   └── terrain_builder.h/cpp
│   └── ui/
│       ├── control_panel.h/cpp
│       └── status_display.h/cpp
├── include/
├── CMakeLists.txt (or Makefile)
├── README.md
└── build/
```

**Deliverables:**
- Working development environment
- Project skeleton with build system
- Basic "Hello World" 3D window

---

## Phase 2: Network Communication Layer (Days 3-5)

### 2.1 UDP Socket Implementation
**Tasks:**
- [ ] Create UDP socket wrapper class
- [ ] Implement non-blocking socket operations
- [ ] Handle socket binding and connection
- [ ] Implement error handling and logging
- [ ] Test basic UDP send/receive

**Key Classes:**
```cpp
class UDPSocket {
    int createSocket();
    bool bind(int port);
    ssize_t receive(void* buffer, size_t size);
    ssize_t send(const void* data, size_t size, int port);
};
```

**Deliverables:**
- Working UDP socket class
- Unit tests for socket operations

### 2.2 Multi-Rover Connection Manager
**Tasks:**
- [ ] Create connection manager for 5 rovers
- [ ] Implement port mapping (9001-9005, 10001-10005, etc.)
- [ ] Set up separate sockets for each data stream
- [ ] Implement connection status tracking
- [ ] Add reconnection logic

**Key Classes:**
```cpp
class RoverConnection {
    int roverID;
    UDPSocket poseSocket;
    UDPSocket lidarSocket;
    UDPSocket telemSocket;
    UDPSocket cmdSocket;
    bool isConnected;
};
```

**Deliverables:**
- Multi-rover connection manager
- Connection status monitoring

### 2.3 Packet Parser Implementation
**Tasks:**
- [ ] Implement PosePacket parser
- [ ] Implement LidarPacket parser with chunk handling
- [ ] Implement VehicleTelem parser
- [ ] Handle endianness (network byte order)
- [ ] Validate packet integrity
- [ ] Add timestamp correlation logic

**Key Classes:**
```cpp
class PacketParser {
    PosePacket parsePose(const uint8_t* data, size_t size);
    LidarPacket parseLidar(const uint8_t* data, size_t size);
    VehicleTelem parseTelem(const uint8_t* data, size_t size);
    bool validatePacket(const uint8_t* data, size_t size, PacketType type);
};
```

**Deliverables:**
- Complete packet parsing system
- Unit tests with sample packets

### 2.4 Data Reception Thread
**Tasks:**
- [ ] Create separate thread for UDP reception
- [ ] Implement thread-safe data queues
- [ ] Handle 10Hz data rate from 5 rovers
- [ ] Implement packet buffering
- [ ] Add thread synchronization

**Key Classes:**
```cpp
class DataReceiver {
    std::thread receiverThread;
    ThreadSafeQueue<PosePacket> poseQueue;
    ThreadSafeQueue<LidarPacket> lidarQueue;
    ThreadSafeQueue<VehicleTelem> telemQueue;
    void receiverLoop();
};
```

**Deliverables:**
- Multi-threaded data reception system
- Thread-safe data structures

---

## Phase 3: Data Management & Processing (Days 6-8)

### 3.1 Rover State Management
**Tasks:**
- [ ] Create RoverState class to store current state
- [ ] Store position, orientation, button states
- [ ] Implement state update methods
- [ ] Add timestamp tracking
- [ ] Thread-safe state access

**Key Classes:**
```cpp
class RoverState {
    int roverID;
    glm::vec3 position;
    glm::vec3 rotation; // roll, pitch, yaw in degrees
    uint8_t buttonStates;
    double lastUpdateTime;
    std::mutex stateMutex;
};
```

**Deliverables:**
- Rover state management system
- Thread-safe state updates

### 3.2 LiDAR Chunk Reassembly
**Tasks:**
- [ ] Implement chunk buffer per rover
- [ ] Track chunks by timestamp and chunkIndex
- [ ] Reassemble complete point clouds
- [ ] Handle out-of-order chunks
- [ ] Implement timeout for incomplete chunks
- [ ] Memory management for point clouds

**Key Classes:**
```cpp
class ChunkReassembler {
    struct ChunkBuffer {
        std::map<uint32_t, LidarPacket> chunks;
        double timestamp;
        uint32_t totalChunks;
        std::chrono::time_point<std::chrono::steady_clock> receivedTime;
    };
    std::map<double, ChunkBuffer> buffers;
    PointCloud reassemble(double timestamp);
    void cleanupOldBuffers();
};
```

**Deliverables:**
- Chunk reassembly system
- Point cloud reconstruction

### 3.3 Point Cloud Data Structure
**Tasks:**
- [ ] Create PointCloud class
- [ ] Store points efficiently (vector of vec3)
- [ ] Add metadata (timestamp, rover ID)
- [ ] Implement point cloud operations (merge, filter)
- [ ] Optimize memory usage

**Key Classes:**
```cpp
class PointCloud {
    std::vector<glm::vec3> points;
    int roverID;
    double timestamp;
    void addPoints(const std::vector<LidarPoint>& newPoints);
    size_t size() const;
};
```

**Deliverables:**
- Efficient point cloud data structure
- Point cloud operations

### 3.4 Terrain Map Builder
**Tasks:**
- [ ] Design terrain data structure (grid, octree, or mesh)
- [ ] Implement point accumulation from all rovers
- [ ] Generate surface mesh from points
- [ ] Update terrain incrementally
- [ ] Optimize for real-time updates

**Key Classes:**
```cpp
class TerrainMap {
    // Option 1: Grid-based
    std::vector<std::vector<float>> heightGrid;
    float gridResolution;
    
    // Option 2: Point-based with mesh generation
    std::vector<glm::vec3> terrainPoints;
    std::vector<glm::uvec3> triangles;
    
    void addPoint(const glm::vec3& point);
    void updateMesh();
    Mesh generateMesh();
};
```

**Deliverables:**
- Terrain mapping system
- Real-time terrain updates

---

## Phase 4: 3D Rendering System (Days 9-12)

### 4.1 OpenGL Initialization
**Tasks:**
- [ ] Set up OpenGL context (via GLFW)
- [ ] Initialize Dear ImGui for UI
- [ ] Configure OpenGL settings (depth test, blending)
- [ ] Set up viewport and projection
- [ ] Create shader programs

**Key Components:**
- Vertex shader for 3D rendering
- Fragment shader for coloring
- Shader for point cloud rendering
- Shader for terrain mesh rendering

**Deliverables:**
- Working OpenGL context
- Basic rendering pipeline

### 4.2 Camera System
**Tasks:**
- [ ] Implement Camera class with position/orientation
- [ ] Create view and projection matrices
- [ ] Implement free camera controls (mouse/keyboard)
- [ ] Add rover follow mode
- [ ] Smooth camera transitions

**Key Classes:**
```cpp
class Camera {
    glm::vec3 position;
    glm::vec3 target;
    glm::vec3 up;
    float fov;
    float nearPlane, farPlane;
    
    glm::mat4 getViewMatrix();
    glm::mat4 getProjectionMatrix(float aspect);
    void update(float deltaTime);
    void followRover(const RoverState& rover);
};
```

**Deliverables:**
- Functional camera system
- Mouse/keyboard controls

### 4.3 Rover Visualization
**Tasks:**
- [ ] Create 3D model representation for rovers
- [ ] Render rover position and orientation
- [ ] Add visual distinction (colors, labels)
- [ ] Update rovers in real-time
- [ ] Add orientation indicators (arrows, axes)

**Key Components:**
- Simple geometric model (box, cylinder, or loaded mesh)
- Transform matrix calculation from pose
- Color coding per rover

**Deliverables:**
- Visible rovers in 3D scene
- Real-time position updates

### 4.4 LiDAR Point Cloud Rendering
**Tasks:**
- [ ] Implement efficient point rendering
- [ ] Use instancing or vertex arrays
- [ ] Add point size and color controls
- [ ] Implement level-of-detail (LOD)
- [ ] Optimize for large point counts

**Key Techniques:**
- Vertex Buffer Objects (VBOs)
- Point sprites or instanced rendering
- Frustum culling
- Color by rover or by height

**Deliverables:**
- Point cloud visualization
- Performance-optimized rendering

### 4.5 Terrain Rendering
**Tasks:**
- [ ] Render terrain mesh
- [ ] Add height-based coloring
- [ ] Implement texture or wireframe modes
- [ ] Update mesh in real-time
- [ ] Optimize mesh updates

**Key Components:**
- Mesh generation from terrain data
- Dynamic VBO updates
- Terrain shader with height coloring

**Deliverables:**
- Terrain visualization
- Real-time terrain updates

---

## Phase 5: User Interface (Days 13-15)

### 5.1 UI Framework Setup
**Tasks:**
- [ ] Integrate Dear ImGui with OpenGL
- [ ] Set up UI rendering loop
- [ ] Create main window layout
- [ ] Design UI panels and widgets

**Deliverables:**
- Working UI framework
- Basic window layout

### 5.2 Rover Selection Panel
**Tasks:**
- [ ] Create rover selection buttons/list
- [ ] Display current selected rover
- [ ] Implement rover switching logic
- [ ] Visual feedback for selection
- [ ] Keyboard shortcuts (1-5 keys)

**UI Components:**
- Radio buttons or list for rover selection
- Highlight selected rover in 3D view
- Display rover ID/name

**Deliverables:**
- Rover selection interface
- Seamless rover switching

### 5.3 Status Display Panel
**Tasks:**
- [ ] Display selected rover's position (X, Y, Z)
- [ ] Display selected rover's orientation (roll, pitch, yaw)
- [ ] Display button states (4 buttons, ON/OFF)
- [ ] Update status in real-time
- [ ] Format numbers clearly

**UI Components:**
- Text labels for position/orientation
- LED indicators or checkboxes for buttons
- Status update at 10Hz

**Deliverables:**
- Status display panel
- Real-time status updates

### 5.4 Command Control Panel
**Tasks:**
- [ ] Create 4 toggle buttons/checkboxes
- [ ] Implement button state sending
- [ ] Format button command (bitfield)
- [ ] Send UDP commands to selected rover
- [ ] Visual feedback for sent commands

**UI Components:**
- 4 toggle buttons (Button 0-3)
- Send button on command
- Status indicator for command sent

**Deliverables:**
- Command interface
- Button control functionality

### 5.5 Camera Control UI
**Tasks:**
- [ ] Add camera mode selector (Free/Follow)
- [ ] Display current camera mode
- [ ] Add "Focus on Rover" button
- [ ] Add camera reset button
- [ ] Display camera position (optional)

**UI Components:**
- Mode toggle (Free/Follow)
- Focus button
- Reset button

**Deliverables:**
- Camera control interface
- Mode switching

---

## Phase 6: Integration & Optimization (Days 16-18)

### 6.1 System Integration
**Tasks:**
- [ ] Integrate all components (network, data, rendering, UI)
- [ ] Connect data flow: UDP → Parser → State → Renderer
- [ ] Connect UI events to system actions
- [ ] Test end-to-end functionality
- [ ] Fix integration issues

**Integration Points:**
- Data receiver → State manager → Renderer
- UI events → Command sender
- Camera system → Renderer
- Terrain builder → Renderer

**Deliverables:**
- Fully integrated system
- End-to-end functionality

### 6.2 Performance Optimization
**Tasks:**
- [ ] Profile application performance
- [ ] Optimize rendering (LOD, culling, instancing)
- [ ] Optimize data processing (reduce copies, use move semantics)
- [ ] Optimize network handling (reduce latency)
- [ ] Optimize memory usage
- [ ] Target < 50ms end-to-end latency
- [ ] Target ≥ 20 FPS

**Optimization Areas:**
- Point cloud rendering (use instancing)
- Terrain mesh updates (incremental updates)
- Network packet processing (zero-copy where possible)
- UI updates (throttle if needed)

**Deliverables:**
- Performance-optimized application
- Meets latency and FPS requirements

### 6.3 Error Handling & Robustness
**Tasks:**
- [ ] Handle missing UDP packets gracefully
- [ ] Handle incomplete LiDAR chunks
- [ ] Handle rover disconnections
- [ ] Add error logging
- [ ] Add recovery mechanisms
- [ ] Handle edge cases

**Error Scenarios:**
- Missing pose packets
- Incomplete chunk sequences
- Network errors
- Invalid packet data
- Rover timeouts

**Deliverables:**
- Robust error handling
- Graceful degradation

### 6.4 Testing & Validation
**Tasks:**
- [ ] Test with all 5 rovers running
- [ ] Test with noise-enabled emulator
- [ ] Test button commands
- [ ] Test camera controls
- [ ] Test terrain mapping
- [ ] Measure latency and FPS
- [ ] Test edge cases

**Test Scenarios:**
- All rovers active simultaneously
- Rapid rover switching
- Rapid button toggling
- Long-running sessions
- High point cloud density

**Deliverables:**
- Comprehensive test results
- Performance benchmarks

---

## Phase 7: Polish & Documentation (Days 19-20)

### 7.1 Code Cleanup
**Tasks:**
- [ ] Code review and refactoring
- [ ] Add code comments
- [ ] Remove debug code
- [ ] Standardize code style
- [ ] Optimize includes

**Deliverables:**
- Clean, well-commented code

### 7.2 Build System & Deployment
**Tasks:**
- [ ] Finalize build system (CMake/Makefile)
- [ ] Create installation instructions
- [ ] Test compilation on clean system
- [ ] Create release build
- [ ] Optional: Create executable package

**Deliverables:**
- Working build system
- Compilation instructions

### 7.3 Documentation
**Tasks:**
- [ ] Write comprehensive README
- [ ] Document architecture (optional)
- [ ] Document key algorithms
- [ ] Create usage guide
- [ ] Document known limitations

**README Sections:**
- Overview
- Requirements
- Installation
- Building
- Running
- Usage
- Controls
- Troubleshooting

**Deliverables:**
- Complete documentation
- User guide

---

## Technical Implementation Details

### Recommended Technology Stack

**Option A: C++ with OpenGL (Recommended)**
- **Language:** C++17/20
- **Graphics:** OpenGL 3.3+ with GLFW
- **UI:** Dear ImGui
- **Math:** GLM (OpenGL Mathematics)
- **Build:** CMake
- **Pros:** High performance, full control, lightweight
- **Cons:** More low-level work

**Option B: Qt with Qt3D**
- **Language:** C++
- **Framework:** Qt 6 with Qt3D
- **Build:** CMake with Qt
- **Pros:** Integrated UI and 3D, cross-platform
- **Cons:** Larger dependency, more complex

**Option C: Python with VTK**
- **Language:** Python 3
- **Graphics:** VTK (Visualization Toolkit)
- **UI:** PyQt or Tkinter
- **Build:** pip/setuptools
- **Pros:** Rapid development, rich libraries
- **Cons:** Lower performance, larger runtime

### Key Algorithms

#### 1. Chunk Reassembly Algorithm
```
For each received LidarPacket:
    1. Extract timestamp, chunkIndex, totalChunks
    2. Check if buffer exists for this timestamp
    3. If not, create new ChunkBuffer
    4. Store chunk in buffer[timestamp][chunkIndex]
    5. If all chunks received (chunkIndex == totalChunks - 1):
        - Reassemble complete point cloud
        - Send to renderer
        - Remove buffer
    6. Cleanup buffers older than timeout (e.g., 1 second)
```

#### 2. Terrain Map Update Algorithm
```
For each complete point cloud:
    1. Transform points to world coordinates
    2. Add points to terrain accumulator
    3. If point count threshold reached:
        - Generate/update mesh
        - Update renderer
    4. Use spatial data structure (grid/octree) for efficiency
```

#### 3. Rendering Pipeline
```
Main Loop:
    1. Process UI events
    2. Update camera
    3. Receive data packets (non-blocking)
    4. Update rover states
    5. Reassemble LiDAR chunks
    6. Update terrain map
    7. Render:
        a. Clear buffers
        b. Set up camera matrices
        c. Render terrain
        d. Render point clouds
        e. Render rovers
        f. Render UI overlay
    8. Swap buffers
    9. Sleep to maintain frame rate
```

### Performance Targets

| Metric | Target | Measurement Method |
|--------|--------|-------------------|
| End-to-end latency | < 50ms | Time from UDP receive to screen update |
| Frame rate | ≥ 20 FPS | FPS counter in UI |
| UI responsiveness | < 100ms | Time from click to visual feedback |
| Memory usage | < 2GB | System monitor |
| CPU usage | < 80% on one core | System monitor |

### Risk Mitigation

| Risk | Impact | Mitigation |
|------|--------|------------|
| Performance not meeting targets | High | Early profiling, optimization, LOD techniques |
| Chunk reassembly complexity | Medium | Thorough testing, timeout handling |
| Terrain mapping performance | Medium | Efficient data structures, incremental updates |
| UI responsiveness | Low | Async operations, UI thread separation |
| Network packet loss | Low | Graceful handling, state interpolation |

---

## Timeline Summary

| Phase | Duration | Key Deliverables |
|-------|----------|-----------------|
| Phase 1: Setup | 2 days | Project structure, environment |
| Phase 2: Network | 3 days | UDP communication, packet parsing |
| Phase 3: Data Management | 3 days | State management, chunk reassembly |
| Phase 4: Rendering | 4 days | 3D visualization, camera |
| Phase 5: UI | 3 days | Control panels, status display |
| Phase 6: Integration | 3 days | Full system, optimization |
| Phase 7: Polish | 2 days | Documentation, final build |
| **Total** | **20 days** | **Complete application** |

---

## Success Metrics

### Functional Success
- ✅ All 5 rovers visible and updating
- ✅ LiDAR point clouds rendering
- ✅ Terrain map building
- ✅ Camera controls working
- ✅ Rover selection and following
- ✅ Button commands functional

### Performance Success
- ✅ Latency < 50ms
- ✅ FPS ≥ 20
- ✅ No UI lag
- ✅ Runs on target hardware

### Code Quality Success
- ✅ Clean, maintainable code
- ✅ Well-documented
- ✅ Proper error handling
- ✅ Builds successfully

---

**End of Implementation Plan**

