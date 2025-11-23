# PR-by-PR Implementation Strategy
## Tech Stack: OpenGL + C++ + GLFW + Dear ImGui

---

## PR 1: Project Foundation & Build System
**Branch**: `pr1-project-foundation`

**Files to Create**:
- `CMakeLists.txt` or `Makefile`
- `src/main.cpp` (basic skeleton)
- `README.md` (setup instructions)
- `.gitignore`

**Dependencies to Add**:
- OpenGL (system library)
- GLFW3 (windowing)
- Dear ImGui (UI)
- GLM (math library)

**Implementation**:
- Create basic CMake build system
- Initialize GLFW window
- Create empty main loop
- Window should open and close cleanly

**Acceptance Criteria**:
- ✅ Project compiles with `cmake . && make`
- ✅ Window opens (800x600, blank)
- ✅ Window closes on ESC or close button
- ✅ No memory leaks

---

## PR 2: UDP Socket Infrastructure
**Branch**: `pr2-udp-sockets`

**Files to Create**:
- `src/network/udp_socket.h`
- `src/network/udp_socket.cpp`

**Implementation**:
- Create UDPSocket class
- Methods: `create()`, `bind(port)`, `send(data, size, port)`, `receive(buffer, size)`
- Non-blocking receive option
- Error handling and logging
- Test with simple echo server/client

**Acceptance Criteria**:
- ✅ Can create UDP sockets
- ✅ Can send/receive test packets
- ✅ Non-blocking mode works
- ✅ Error handling works

---

## PR 3: Packet Parser Implementation
**Branch**: `pr3-packet-parser`

**Files to Create**:
- `src/network/packet_parser.h`
- `src/network/packet_parser.cpp`
- `src/network/packet_types.h`

**Implementation**:
- Define packet structures (PosePacket, LidarPacket, VehicleTelem)
- Parser functions for each packet type
- Endianness conversion (network byte order)
- Packet validation
- Unit tests with sample binary data

**Acceptance Criteria**:
- ✅ Parses PosePacket correctly
- ✅ Parses LidarPacket correctly
- ✅ Parses VehicleTelem correctly
- ✅ Handles malformed packets
- ✅ Tests pass

---

## PR 4: Multi-Rover Connection Manager
**Branch**: `pr4-rover-connections`

**Files to Create**:
- `src/network/rover_connection.h`
- `src/network/rover_connection.cpp`
- `src/network/rover_manager.h`
- `src/network/rover_manager.cpp`

**Implementation**:
- RoverConnection class (one per rover)
- Port mapping: pose (9001-9005), lidar (10001-10005), telem (11001-11005), cmd (8001-8005)
- RoverManager to manage all 5 connections
- Connection status tracking
- Initialize all connections

**Acceptance Criteria**:
- ✅ Creates connections for all 5 rovers
- ✅ Tracks connection status
- ✅ Ports mapped correctly
- ✅ Handles connection failures

---

## PR 5: Data Reception Thread
**Branch**: `pr5-data-reception`

**Files to Create**:
- `src/data/data_receiver.h`
- `src/data/data_receiver.cpp`
- `src/data/thread_safe_queue.h`

**Implementation**:
- Thread-safe queue template
- DataReceiver class with separate thread
- Non-blocking UDP receive in loop
- Push packets to queues (pose, lidar, telem)
- Thread synchronization
- Start/stop thread methods

**Acceptance Criteria**:
- ✅ Receives packets from all rovers
- ✅ Non-blocking on main thread
- ✅ Thread-safe queue operations
- ✅ Can start/stop thread cleanly

---

## PR 6: Rover State Management
**Branch**: `pr6-rover-state`

**Files to Create**:
- `src/data/rover_state.h`
- `src/data/rover_state.cpp`

**Implementation**:
- RoverState struct/class
- Fields: position (vec3), rotation (vec3), buttonStates (uint8_t), timestamp
- Thread-safe getters/setters
- Update methods
- Store state for all 5 rovers

**Acceptance Criteria**:
- ✅ Stores state for all rovers
- ✅ Thread-safe updates
- ✅ State accessible from renderer
- ✅ Updates correctly from packets

---

## PR 7: LiDAR Chunk Reassembly
**Branch**: `pr7-chunk-reassembly`

**Files to Create**:
- `src/data/chunk_reassembler.h`
- `src/data/chunk_reassembler.cpp`

**Implementation**:
- ChunkBuffer structure (map of chunks by index)
- Timestamp-based chunk tracking
- Reassembly logic (collect chunks, verify completeness)
- Timeout mechanism (cleanup old incomplete chunks)
- Return complete PointCloud when ready

**Acceptance Criteria**:
- ✅ Reassembles complete point clouds
- ✅ Handles out-of-order chunks
- ✅ Handles missing chunks (timeout)
- ✅ Memory cleanup works

---

## PR 8: Point Cloud Data Structure
**Branch**: `pr8-point-cloud`

**Files to Create**:
- `src/data/point_cloud.h`
- `src/data/point_cloud.cpp`

**Implementation**:
- PointCloud class
- Store points as vector<vec3>
- Metadata: roverID, timestamp
- Methods: addPoints(), size(), clear()
- Memory efficient storage

**Acceptance Criteria**:
- ✅ Stores points efficiently
- ✅ Supports large point counts
- ✅ Memory usage reasonable
- ✅ Fast add/clear operations

---

## PR 9: OpenGL Rendering Setup
**Branch**: `pr9-opengl-setup`

**Files to Create**:
- `src/renderer/renderer.h`
- `src/renderer/renderer.cpp`
- `src/renderer/shaders/basic.vert`
- `src/renderer/shaders/basic.frag`

**Implementation**:
- Initialize OpenGL context (via GLFW)
- Load basic shaders
- Set up viewport
- Clear color/depth buffers
- Basic render loop
- OpenGL error checking

**Acceptance Criteria**:
- ✅ OpenGL context created
- ✅ Shaders compile
- ✅ Window renders (colored background)
- ✅ No OpenGL errors

---

## PR 10: Camera System
**Branch**: `pr10-camera`

**Files to Create**:
- `src/renderer/camera.h`
- `src/renderer/camera.cpp`
- `src/input/input_handler.h`
- `src/input/input_handler.cpp`

**Implementation**:
- Camera class with position, target, up vectors
- View and projection matrix calculation (GLM)
- Mouse input: left-drag rotate, right-drag pan, wheel zoom
- Keyboard input: WASD/arrows move
- Update camera in render loop

**Acceptance Criteria**:
- ✅ Camera moves with mouse
- ✅ Camera moves with keyboard
- ✅ Smooth movement
- ✅ View matrix updates correctly

---

## PR 11: Rover Visualization
**Branch**: `pr11-rover-rendering`

**Files to Create**:
- `src/renderer/rover_renderer.h`
- `src/renderer/rover_renderer.cpp`
- `src/renderer/models/simple_rover.h`

**Implementation**:
- Simple rover model (box or cylinder mesh)
- Transform matrix from rover pose (position + rotation)
- Render all 5 rovers
- Color coding per rover
- Update transforms from rover state

**Acceptance Criteria**:
- ✅ All 5 rovers visible
- ✅ Correct positions
- ✅ Correct orientations
- ✅ Visual distinction (colors)

---

## PR 12: Point Cloud Rendering
**Branch**: `pr12-point-cloud-rendering`

**Files to Create**:
- `src/renderer/point_cloud_renderer.h`
- `src/renderer/point_cloud_renderer.cpp`
- `src/renderer/shaders/point.vert`
- `src/renderer/shaders/point.frag`

**Implementation**:
- VBO setup for point data
- Point rendering shader
- Update VBO with new points
- Render points as GL_POINTS
- Color by rover or height
- Efficient updates (only when data changes)

**Acceptance Criteria**:
- ✅ Point clouds render
- ✅ Updates in real-time
- ✅ Performance acceptable (≥20 FPS)
- ✅ Colors distinguish rovers

---

## PR 13: Terrain Map Builder
**Branch**: `pr13-terrain-builder`

**Files to Create**:
- `src/data/terrain_map.h`
- `src/data/terrain_map.cpp`

**Implementation**:
- TerrainMap class
- Grid-based or point-based storage
- Accumulate points from all rovers
- Generate mesh from accumulated points
- Incremental update mechanism
- Spatial indexing for efficiency

**Acceptance Criteria**:
- ✅ Accumulates points
- ✅ Generates mesh
- ✅ Updates incrementally
- ✅ Memory efficient

---

## PR 14: Terrain Rendering
**Branch**: `pr14-terrain-rendering`

**Files to Create**:
- `src/renderer/terrain_renderer.h`
- `src/renderer/terrain_renderer.cpp`
- `src/renderer/shaders/terrain.vert`
- `src/renderer/shaders/terrain.frag`

**Implementation**:
- Render terrain mesh
- Height-based coloring
- Update VBO when terrain changes
- Terrain shader with lighting
- Wireframe/solid mode option

**Acceptance Criteria**:
- ✅ Terrain renders
- ✅ Updates in real-time
- ✅ Visual quality good
- ✅ Performance acceptable

---

## PR 15: Data Processing Integration
**Branch**: `pr15-data-integration`

**Files to Modify**:
- `src/main.cpp`
- `src/data/data_receiver.cpp`

**Implementation**:
- Connect data receiver to state manager
- Process pose packets → update rover states
- Process lidar packets → reassemble → update point clouds
- Process telem packets → update button states
- Update terrain map from point clouds
- Data flow: UDP → Parser → State → Renderer

**Acceptance Criteria**:
- ✅ Data flows end-to-end
- ✅ Rover states update
- ✅ Point clouds update
- ✅ Terrain updates
- ✅ No data loss

---

## PR 16: ImGui UI Framework
**Branch**: `pr16-imgui-setup`

**Files to Create**:
- `src/ui/ui_manager.h`
- `src/ui/ui_manager.cpp`

**Implementation**:
- Initialize ImGui with OpenGL backend
- Create ImGui context
- Render UI in render loop
- Basic window layout
- UI overlay on 3D viewport

**Acceptance Criteria**:
- ✅ ImGui renders
- ✅ UI overlays 3D view
- ✅ No conflicts with OpenGL
- ✅ UI is responsive

---

## PR 17: Rover Selection Panel
**Branch**: `pr17-rover-selection`

**Files to Create**:
- `src/ui/rover_panel.h`
- `src/ui/rover_panel.cpp`

**Implementation**:
- Rover selection buttons (1-5)
- Current selection display
- Selection state management
- Visual highlight of selected rover
- Keyboard shortcuts (1-5 keys)

**Acceptance Criteria**:
- ✅ Can select any rover
- ✅ Selection updates UI
- ✅ Keyboard shortcuts work
- ✅ Visual feedback clear

---

## PR 18: Status Display Panel
**Branch**: `pr18-status-display`

**Files to Create**:
- `src/ui/status_panel.h`
- `src/ui/status_panel.cpp`

**Implementation**:
- Display position (X, Y, Z)
- Display orientation (roll, pitch, yaw)
- Display button states (4 buttons, ON/OFF indicators)
- Update from selected rover state
- Format numbers clearly

**Acceptance Criteria**:
- ✅ Displays all status info
- ✅ Updates in real-time
- ✅ Clear and readable
- ✅ Formats correctly

---

## PR 19: Button Command Interface
**Branch**: `pr19-button-commands`

**Files to Create**:
- `src/network/command_sender.h`
- `src/network/command_sender.cpp`
- `src/ui/command_panel.h`
- `src/ui/command_panel.cpp`

**Implementation**:
- CommandSender class
- Format button command (1-byte bitfield)
- Send UDP command to rover
- UI: 4 toggle buttons
- Visual feedback on send
- Update button states from telemetry

**Acceptance Criteria**:
- ✅ Can toggle all 4 buttons
- ✅ Commands sent via UDP
- ✅ Button states update
- ✅ Visual feedback works

---

## PR 20: Camera Follow Mode
**Branch**: `pr20-camera-follow`

**Files to Modify**:
- `src/renderer/camera.cpp`
- `src/ui/ui_manager.cpp`

**Implementation**:
- Follow mode toggle in camera
- Camera follows selected rover position
- Smooth camera transitions
- Exit follow mode (ESC or button)
- Focus on rover button
- Update camera in follow mode

**Acceptance Criteria**:
- ✅ Camera follows rover
- ✅ Smooth movement
- ✅ Can exit follow mode
- ✅ Focus button works

---

## PR 21: Performance Optimization
**Branch**: `pr21-optimization`

**Files to Modify**:
- All renderer files
- Data processing files

**Implementation**:
- Profile with gprof or similar
- Optimize point cloud rendering (instancing, LOD)
- Optimize terrain updates (incremental)
- Reduce memory copies (move semantics)
- Optimize network handling
- Frustum culling
- Level of detail for point clouds

**Acceptance Criteria**:
- ✅ Latency < 50ms
- ✅ FPS ≥ 20
- ✅ Memory usage reasonable
- ✅ CPU usage acceptable

---

## PR 22: Error Handling & Robustness
**Branch**: `pr22-error-handling`

**Files to Modify**:
- All network files
- All data processing files

**Implementation**:
- Handle missing UDP packets gracefully
- Handle incomplete chunk sequences
- Handle rover disconnections
- Error logging system
- Recovery mechanisms
- State validation
- Graceful degradation

**Acceptance Criteria**:
- ✅ Handles errors gracefully
- ✅ No crashes on errors
- ✅ Logs errors appropriately
- ✅ Recovers from failures

---

## PR 23: Testing & Validation
**Branch**: `pr23-testing`

**Files to Create**:
- `tests/` directory
- Test scripts
- Performance benchmarks

**Implementation**:
- Test with all 5 rovers running
- Test with noise enabled
- Test button commands
- Test camera controls
- Test terrain mapping
- Performance benchmarks
- Edge case testing

**Acceptance Criteria**:
- ✅ All features tested
- ✅ Performance meets targets
- ✅ Edge cases handled
- ✅ Benchmarks documented

---

## PR 24: Code Cleanup & Documentation
**Branch**: `pr24-cleanup`

**Files to Modify**:
- All source files
- `README.md`

**Implementation**:
- Code review and refactoring
- Add code comments
- Remove debug code
- Update README with:
  - Installation instructions
  - Build instructions
  - Usage guide
  - Controls reference
- Final documentation pass

**Acceptance Criteria**:
- ✅ Clean, commented code
- ✅ Complete README
- ✅ No debug code
- ✅ Ready for submission

---

## Development Workflow

1. **Start PR**: Create feature branch from main
   ```bash
   git checkout -b pr1-project-foundation
   ```

2. **Implement**: Write code, test locally

3. **Commit**: Small, logical commits
   ```bash
   git add .
   git commit -m "Add CMake build system"
   ```

4. **Push & Create PR**: Push branch and create PR
   ```bash
   git push origin pr1-project-foundation
   ```

5. **Review**: Address feedback, update PR

6. **Merge**: Merge to main after approval

7. **Next PR**: Start next PR from updated main

---

## Quick Start Commands

```bash
# Setup project
mkdir -p src/{network,data,renderer,ui,input}
mkdir -p src/renderer/shaders
mkdir -p tests

# Build (after PR 1)
cmake .
make

# Run
./rover_visualizer

# Test with emulator
make extract  # Extract data files
make          # Build emulator
make run      # Run all 5 rovers
# Then run your application
```

---

## Dependencies Installation (Ubuntu 22.04)

```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    libglfw3-dev \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    libglm-dev

# ImGui (clone as submodule or download)
git submodule add https://github.com/ocornut/imgui.git third_party/imgui
```

---

## Estimated Timeline

- **PRs 1-5**: 3-4 days (foundation)
- **PRs 6-8**: 2-3 days (data layer)
- **PRs 9-14**: 4-5 days (rendering)
- **PRs 15-16**: 1-2 days (integration)
- **PRs 17-20**: 2-3 days (UI features)
- **PRs 21-24**: 3-4 days (polish)

**Total: ~15-21 days**

---

## Success Metrics Per PR

Each PR should:
- ✅ Compile without errors
- ✅ Run without crashes
- ✅ Meet acceptance criteria
- ✅ Not break previous functionality
- ✅ Include basic tests if applicable

