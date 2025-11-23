# Implementation Plan by Pull Request

## PR Structure Overview

Each PR should be:
- Self-contained and reviewable
- Buildable and testable independently
- Focused on a single feature/component
- Small enough for easy review

---

## PR 1: Project Foundation & Build System
**Goal**: Set up project structure and build system

**Changes**:
- Create project directory structure
- Set up CMake or Makefile
- Add basic dependencies (OpenGL, GLFW, ImGui)
- Create main application skeleton
- Basic window creation (empty 3D viewport)
- README with setup instructions

**Acceptance Criteria**:
- Project compiles successfully
- Window opens with blank 3D viewport
- No runtime errors

---

## PR 2: UDP Socket Infrastructure
**Goal**: Basic UDP communication layer

**Changes**:
- UDP socket wrapper class
- Socket creation and binding
- Basic send/receive functionality
- Error handling
- Unit tests for socket operations

**Acceptance Criteria**:
- Can create UDP sockets
- Can send/receive test packets
- Handles errors gracefully

---

## PR 3: Packet Parser Implementation
**Goal**: Parse binary UDP packets

**Changes**:
- PosePacket parser
- LidarPacket parser
- VehicleTelem parser
- Endianness handling
- Packet validation
- Unit tests with sample packets

**Acceptance Criteria**:
- Correctly parses all packet types
- Handles malformed packets
- Tests pass

---

## PR 4: Multi-Rover Connection Manager
**Goal**: Connect to all 5 rovers

**Changes**:
- RoverConnection class
- Port mapping (9001-9005, 10001-10005, etc.)
- Connection status tracking
- Initialize connections for all rovers

**Acceptance Criteria**:
- Connects to all 5 rover ports
- Tracks connection status
- Handles connection failures

---

## PR 5: Data Reception Thread
**Goal**: Receive data from rovers asynchronously

**Changes**:
- Separate thread for UDP reception
- Thread-safe queues for packets
- Non-blocking socket operations
- Data buffering
- Thread synchronization

**Acceptance Criteria**:
- Receives packets from all rovers
- No blocking on main thread
- Thread-safe operations

---

## PR 6: Rover State Management
**Goal**: Store and update rover states

**Changes**:
- RoverState class
- Position/orientation storage
- Button state tracking
- Thread-safe state updates
- State getters/setters

**Acceptance Criteria**:
- Stores state for all 5 rovers
- Thread-safe updates
- State accessible from renderer

---

## PR 7: LiDAR Chunk Reassembly
**Goal**: Reassemble chunked LiDAR packets

**Changes**:
- Chunk buffer management
- Timestamp-based chunk tracking
- Reassembly logic
- Timeout handling for incomplete chunks
- Point cloud reconstruction

**Acceptance Criteria**:
- Reassembles complete point clouds
- Handles out-of-order chunks
- Cleans up incomplete chunks

---

## PR 8: Point Cloud Data Structure
**Goal**: Efficient point cloud storage

**Changes**:
- PointCloud class
- Efficient point storage
- Metadata (timestamp, rover ID)
- Point cloud operations

**Acceptance Criteria**:
- Stores points efficiently
- Supports large point counts
- Memory efficient

---

## PR 9: Basic OpenGL Rendering Setup
**Goal**: Initialize OpenGL and basic rendering

**Changes**:
- OpenGL context initialization
- Basic shader setup
- Viewport configuration
- Clear and swap buffers
- Basic rendering loop

**Acceptance Criteria**:
- OpenGL context created
- Window renders (even if blank)
- No OpenGL errors

---

## PR 10: Camera System
**Goal**: 3D camera with controls

**Changes**:
- Camera class
- View and projection matrices
- Mouse controls (rotate, pan)
- Keyboard controls (WASD/arrows)
- Camera update logic

**Acceptance Criteria**:
- Camera moves with mouse/keyboard
- Smooth camera movement
- View updates correctly

---

## PR 11: Rover Visualization
**Goal**: Render rovers in 3D scene

**Changes**:
- Simple rover 3D model (box/cylinder)
- Transform matrix from pose
- Render rovers at correct positions
- Color coding per rover
- Orientation visualization

**Acceptance Criteria**:
- All 5 rovers visible
- Correct positions and orientations
- Visual distinction between rovers

---

## PR 12: Point Cloud Rendering
**Goal**: Render LiDAR point clouds

**Changes**:
- Point rendering shader
- VBO setup for points
- Efficient point rendering
- Color coding
- Update points dynamically

**Acceptance Criteria**:
- Point clouds render correctly
- Updates in real-time
- Performance acceptable

---

## PR 13: Terrain Map Builder
**Goal**: Build terrain from accumulated points

**Changes**:
- Terrain data structure
- Point accumulation logic
- Mesh generation
- Terrain update mechanism

**Acceptance Criteria**:
- Accumulates points from all rovers
- Generates terrain mesh
- Updates incrementally

---

## PR 14: Terrain Rendering
**Goal**: Render terrain map

**Changes**:
- Terrain mesh rendering
- Height-based coloring
- Dynamic mesh updates
- Terrain shader

**Acceptance Criteria**:
- Terrain renders correctly
- Updates in real-time
- Visual quality acceptable

---

## PR 15: Data Processing Integration
**Goal**: Connect data reception to state updates

**Changes**:
- Process received packets
- Update rover states
- Reassemble LiDAR chunks
- Update point clouds
- Update terrain map

**Acceptance Criteria**:
- Data flows from UDP to visualization
- States update correctly
- Point clouds update
- Terrain updates

---

## PR 16: UI Framework Integration
**Goal**: Add ImGui for UI

**Changes**:
- ImGui initialization
- UI rendering loop
- Basic window layout
- UI overlay on 3D viewport

**Acceptance Criteria**:
- UI renders on top of 3D view
- No conflicts with 3D rendering
- UI is responsive

---

## PR 17: Rover Selection Panel
**Goal**: UI for selecting rovers

**Changes**:
- Rover selection buttons/list
- Current selection display
- Selection logic
- Visual feedback
- Keyboard shortcuts (1-5)

**Acceptance Criteria**:
- Can select any rover
- Selection updates UI
- Keyboard shortcuts work

---

## PR 18: Status Display Panel
**Goal**: Show rover status information

**Changes**:
- Position display (X, Y, Z)
- Orientation display (roll, pitch, yaw)
- Button state indicators
- Real-time updates

**Acceptance Criteria**:
- Displays all status info
- Updates in real-time
- Clear and readable

---

## PR 19: Button Command Interface
**Goal**: Send button commands to rovers

**Changes**:
- Button toggle controls
- Command formatting (bitfield)
- UDP command sending
- Visual feedback
- Command status

**Acceptance Criteria**:
- Can toggle all 4 buttons
- Commands sent via UDP
- Button states update

---

## PR 20: Camera Follow Mode
**Goal**: Follow selected rover

**Changes**:
- Follow mode toggle
- Camera follows rover position
- Smooth transitions
- Exit follow mode
- Focus on rover button

**Acceptance Criteria**:
- Camera follows selected rover
- Smooth movement
- Can exit follow mode

---

## PR 21: Performance Optimization
**Goal**: Meet latency and FPS requirements

**Changes**:
- Profile application
- Optimize rendering (LOD, culling)
- Optimize data processing
- Reduce memory copies
- Optimize network handling

**Acceptance Criteria**:
- Latency < 50ms
- FPS ≥ 20
- Memory usage reasonable

---

## PR 22: Error Handling & Robustness
**Goal**: Handle errors gracefully

**Changes**:
- Handle missing packets
- Handle incomplete chunks
- Handle disconnections
- Error logging
- Recovery mechanisms

**Acceptance Criteria**:
- Handles errors gracefully
- No crashes on errors
- Logs errors appropriately

---

## PR 23: Testing & Validation
**Goal**: Comprehensive testing

**Changes**:
- Test with all 5 rovers
- Test with noise enabled
- Test button commands
- Test edge cases
- Performance benchmarks

**Acceptance Criteria**:
- All features tested
- Performance meets targets
- Edge cases handled

---

## PR 24: Code Cleanup & Documentation
**Goal**: Final polish

**Changes**:
- Code review and refactoring
- Add code comments
- Remove debug code
- Update README
- Final documentation

**Acceptance Criteria**:
- Clean, commented code
- Complete documentation
- Ready for submission

---

## PR Order Summary

**Foundation (PRs 1-5)**: Setup, networking basics
**Data Layer (PRs 6-8)**: State management, chunk handling
**Rendering Core (PRs 9-14)**: OpenGL, camera, visualization
**Integration (PRs 15-16)**: Connect data to rendering, add UI
**UI Features (PRs 17-20)**: Selection, status, commands, follow
**Polish (PRs 21-24)**: Optimization, testing, documentation

---

## Development Workflow

1. Create feature branch for each PR
2. Implement changes
3. Test independently
4. Create PR with description
5. Review and merge
6. Move to next PR

---

## Dependencies Between PRs

- PRs 1-5: Can be parallel (foundation)
- PRs 6-8: Depends on PR 5
- PRs 9-14: Depends on PR 1
- PR 15: Depends on PRs 6-8, 9-14
- PRs 17-20: Depends on PR 16
- PRs 21-24: Depends on all previous

---

## Estimated Timeline

- **PRs 1-5**: 3-4 days (foundation)
- **PRs 6-8**: 2-3 days (data layer)
- **PRs 9-14**: 4-5 days (rendering)
- **PRs 15-16**: 1-2 days (integration)
- **PRs 17-20**: 2-3 days (UI features)
- **PRs 21-24**: 3-4 days (polish)

**Total: ~15-21 days**

