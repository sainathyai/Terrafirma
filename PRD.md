# Product Requirements Document (PRD)
## 3D Visualization & Command System for Autonomous Rovers

**Version:** 1.0  
**Date:** 2024  
**Project:** LiDAR Challenge - TerraFirma

---

## 1. Executive Summary

### 1.1 Overview
Develop a real-time GUI application that visualizes and controls multiple autonomous construction rovers (excavators, bulldozers, roller-compactors) in a 3D environment. The system processes LiDAR data streams from five rovers, updates a terrain map dynamically, and provides an intuitive interface for monitoring and commanding the rovers.

### 1.2 Objectives
- Create a real-time 3D visualization system for multiple autonomous rovers
- Process and display LiDAR point cloud data streams
- Build a dynamic terrain mapping system from LiDAR measurements
- Provide an interactive control interface for rover command and monitoring
- Achieve sub-50ms end-to-end latency for real-time performance

---

## 2. Functional Requirements

### 2.1 3D Visualization of Rover & LiDAR Data

#### 2.1.1 Rover Visualization
- **FR-1.1**: Display all 5 rovers simultaneously in the 3D scene
- **FR-1.2**: Render each rover's position (X, Y, Z coordinates) accurately
- **FR-1.3**: Render each rover's orientation (roll, pitch, yaw in degrees)
- **FR-1.4**: Visually distinguish between different rovers (e.g., color coding, labels)
- **FR-1.5**: Update rover positions and orientations in real-time as new pose data arrives

#### 2.1.2 LiDAR Point Cloud Visualization
- **FR-1.6**: Receive and process LiDAR data packets from all 5 rovers
- **FR-1.7**: Handle chunked LiDAR packets (up to 100 points per chunk)
- **FR-1.8**: Reassemble complete point clouds from multiple chunks using timestamp correlation
- **FR-1.9**: Render LiDAR point clouds in the 3D scene
- **FR-1.10**: Update point cloud visualization dynamically as new data arrives (10Hz rate)
- **FR-1.11**: Associate point clouds with their respective rovers

#### 2.1.3 Terrain Mapping
- **FR-1.12**: Accumulate LiDAR points from all rovers to build a persistent terrain map
- **FR-1.13**: Generate a surface mesh from accumulated point cloud data
- **FR-1.14**: Update the terrain map in real-time as rovers explore the environment
- **FR-1.15**: Visualize the terrain map as a 3D surface in the scene
- **FR-1.16**: Maintain terrain data persistence throughout the session

### 2.2 Camera & Scene Navigation

#### 2.2.1 Free Camera Control
- **FR-2.1**: Allow users to freely reposition the camera in 3D space
- **FR-2.2**: Support camera rotation (pitch, yaw, roll)
- **FR-2.3**: Support camera translation (pan, zoom, move)
- **FR-2.4**: Provide intuitive mouse/keyboard controls for camera manipulation
- **FR-2.5**: Maintain smooth camera movement without lag

#### 2.2.2 Rover Focus & Follow
- **FR-2.6**: Provide a mechanism to select a specific rover
- **FR-2.7**: Implement "focus" mode that centers the camera on the selected rover
- **FR-2.8**: Implement "follow" mode that tracks the selected rover's movement
- **FR-2.9**: Allow users to switch between free camera and follow modes
- **FR-2.10**: Support quick switching between different rovers

### 2.3 Rover Control & Status Interface

#### 2.3.1 Rover Selection & Monitoring
- **FR-3.1**: Provide a UI element to select which rover to monitor/control
- **FR-3.2**: Display the currently selected rover's ID/name prominently
- **FR-3.3**: Support seamless switching between rovers without interruption

#### 2.3.2 Status Display
- **FR-3.4**: Display selected rover's current position (X, Y, Z coordinates)
- **FR-3.5**: Display selected rover's current orientation (roll, pitch, yaw in degrees)
- **FR-3.6**: Display the status of all 4 command buttons (Button 0, 1, 2, 3)
- **FR-3.7**: Show button states as ON/OFF indicators
- **FR-3.8**: Update status information in real-time (10Hz rate)

#### 2.3.3 Command Interface
- **FR-3.9**: Provide controls to toggle each of the 4 buttons (0-3) independently
- **FR-3.10**: Send button state commands to the selected rover via UDP
- **FR-3.11**: Format button commands as 1-byte bitfield (bits 0-3 represent buttons 0-3)
- **FR-3.12**: Provide visual feedback when commands are sent
- **FR-3.13**: Allow users to control buttons while monitoring status updates

### 2.4 Data Communication

#### 2.4.1 UDP Communication
- **FR-4.1**: Receive pose data from all 5 rovers via UDP on localhost
- **FR-4.2**: Receive LiDAR data from all 5 rovers via UDP on localhost
- **FR-4.3**: Receive button telemetry from all 5 rovers via UDP on localhost
- **FR-4.4**: Send button commands to rovers via UDP on localhost
- **FR-4.5**: Handle all UDP communication asynchronously without blocking the UI

#### 2.4.2 Port Management
- **FR-4.6**: Connect to rover pose ports: 9001-9005 (9000 + RoverID)
- **FR-4.7**: Connect to rover LiDAR ports: 10001-10005 (10000 + RoverID)
- **FR-4.8**: Connect to rover telemetry ports: 11001-11005 (11000 + RoverID)
- **FR-4.9**: Send commands to rover command ports: 8001-8005 (8000 + RoverID)

#### 2.4.3 Data Parsing
- **FR-4.10**: Parse binary PosePacket structures (timestamp, position, rotation)
- **FR-4.11**: Parse chunked LidarPacket structures (header + point arrays)
- **FR-4.12**: Reassemble complete point clouds from multiple chunks
- **FR-4.13**: Parse VehicleTelem structures (timestamp, button states)
- **FR-4.14**: Handle endianness correctly (network byte order)

---

## 3. Technical Requirements

### 3.1 Performance Requirements

#### 3.1.1 Latency
- **TR-1.1**: End-to-end latency must be **< 50ms** (from UDP packet receipt to screen update)
- **TR-1.2**: Frame rate must maintain at least **20 FPS** for smooth visualization
- **TR-1.3**: UI responsiveness must be **< 100ms** for user interactions

#### 3.1.2 Resource Usage
- **TR-1.4**: Application must run on standard hardware (Lenovo ThinkPad T16 Gen 3 equivalent)
- **TR-1.5**: Application must run on Ubuntu 22.04 Linux system
- **TR-1.6**: Memory usage should be optimized for handling large point clouds
- **TR-1.7**: CPU usage should allow system to remain responsive

### 3.2 Platform Requirements

#### 3.2.1 Operating System
- **TR-2.1**: Must run on Linux (Ubuntu 22.04 or compatible)
- **TR-2.2**: Must compile and run without specialized hardware requirements
- **TR-2.3**: Must not require GPU acceleration (though it may be utilized if available)

#### 3.2.2 Dependencies
- **TR-2.4**: Should minimize external dependencies
- **TR-2.5**: Should provide clear compilation instructions
- **TR-2.6**: Should include or document all required libraries

### 3.3 Data Structure Requirements

#### 3.3.1 Binary Protocol Compliance
- **TR-3.1**: Must correctly parse packed binary structures (pragma pack(1))
- **TR-3.2**: Must handle PosePacket: 8-byte timestamp + 6 floats (32 bytes total)
- **TR-3.3**: Must handle LidarPacketHeader: 8-byte timestamp + 3 uint32_t + variable points
- **TR-3.4**: Must handle LidarPoint: 3 floats (12 bytes per point)
- **TR-3.5**: Must handle VehicleTelem: 8-byte timestamp + 1-byte button states (9 bytes)
- **TR-3.6**: Must handle variable-length LiDAR packets (header + N points)

#### 3.3.2 Data Rate Handling
- **TR-3.7**: Must process data at 10Hz rate from 5 rovers simultaneously
- **TR-3.8**: Must handle up to 100 LiDAR points per chunk
- **TR-3.9**: Must handle multiple chunks per scan (variable number)
- **TR-3.10**: Must correlate chunks by timestamp and chunkIndex

---

## 4. User Interface Requirements

### 4.1 Layout & Design

#### 4.1.1 Main Window
- **UI-1.1**: Provide a main 3D viewport occupying the majority of the window
- **UI-1.2**: Provide a control panel for rover selection and status
- **UI-1.3**: Provide a command panel for button controls
- **UI-1.4**: Layout should be intuitive and not cluttered

#### 4.1.2 Visual Design
- **UI-1.5**: Use clear visual indicators for rover selection
- **UI-1.6**: Use color coding or icons to distinguish rovers
- **UI-1.7**: Provide clear ON/OFF indicators for button states
- **UI-1.8**: Display numerical values for position and orientation clearly

### 4.2 Interaction Requirements

#### 4.2.1 Mouse Controls
- **UI-2.1**: Left-click drag for camera rotation
- **UI-2.2**: Right-click drag for camera panning
- **UI-2.3**: Mouse wheel for zoom in/out
- **UI-2.4**: Click on rover to select (optional enhancement)

#### 4.2.2 Keyboard Controls
- **UI-2.5**: Arrow keys or WASD for camera movement
- **UI-2.6**: Number keys (1-5) for quick rover selection
- **UI-2.7**: Spacebar or F key for follow mode toggle
- **UI-2.8**: Escape key to exit follow mode

#### 4.2.3 Button Controls
- **UI-2.9**: Provide toggle buttons or checkboxes for each of the 4 rover buttons
- **UI-2.10**: Show immediate visual feedback when buttons are toggled
- **UI-2.11**: Allow rapid toggling of multiple buttons

---

## 5. Data Interface Specifications

### 5.1 Network Protocol

#### 5.1.1 Communication Method
- All communication via **UDP** protocol
- All traffic on **localhost (127.0.0.1)**
- No TCP connections required

#### 5.1.2 Port Assignments
Each rover uses 4 ports:
- **Pose Port**: `9000 + RoverID` (9001-9005)
- **LiDAR Port**: `10000 + RoverID` (10001-10005)
- **Telemetry Port**: `11000 + RoverID` (11001-11005)
- **Command Port**: `8000 + RoverID` (8001-8005)

### 5.2 Data Packet Structures

#### 5.2.1 PosePacket
```cpp
struct PosePacket {
    double timestamp;    // Seconds since emulator start
    float  posX;         // X position
    float  posY;         // Y position
    float  posZ;         // Z position
    float  rotXdeg;      // Roll (degrees)
    float  rotYdeg;      // Pitch (degrees)
    float  rotZdeg;      // Yaw (degrees)
};
```
- Size: 32 bytes (8 + 6*4)
- Sent at: 10Hz
- Format: Binary, packed (pragma pack(1))

#### 5.2.2 LidarPacket
```cpp
struct LidarPacketHeader {
    double   timestamp;       // Same as PosePacket timestamp
    uint32_t chunkIndex;      // Which chunk (0-based)
    uint32_t totalChunks;     // Total chunks for this scan
    uint32_t pointsInThisChunk;
};

struct LidarPoint {
    float x;
    float y;
    float z;
};

struct LidarPacket {
    LidarPacketHeader header;
    LidarPoint points[MAX_LIDAR_POINTS_PER_PACKET]; // Up to 100 points
};
```
- Header size: 24 bytes
- Point size: 12 bytes (3 floats)
- Max points per chunk: 100
- Variable packet size: `sizeof(header) + (pointsInThisChunk * 12)`
- Sent at: 10Hz (multiple chunks per scan)
- Format: Binary, packed

#### 5.2.3 VehicleTelem (Button Status)
```cpp
struct VehicleTelem {
    double timestamp;   // Same as PosePacket timestamp
    uint8_t buttonStates; // Bitfield: bits 0-3 = buttons 0-3
};
```
- Size: 9 bytes
- Sent at: 10Hz
- Format: Binary, packed
- Button encoding: Bit 0 = Button 0, Bit 1 = Button 1, etc.

#### 5.2.4 Button Command
- Format: Single `uint8_t` byte
- Encoding: Bit 0 = Button 0, Bit 1 = Button 1, Bit 2 = Button 2, Bit 3 = Button 3
- Example: `0b00001001` (decimal 9) = Button 0 ON, Button 3 ON, others OFF
- Sent to: Command port (`8000 + RoverID`)

### 5.3 Data Processing Requirements

#### 5.3.1 Chunk Reassembly
- **DP-1**: Collect all chunks for a given timestamp
- **DP-2**: Verify chunkIndex sequence (0 to totalChunks-1)
- **DP-3**: Reassemble complete point cloud when all chunks received
- **DP-4**: Handle out-of-order or missing chunks gracefully
- **DP-5**: Timeout old incomplete chunks to prevent memory leaks

#### 5.3.2 Timestamp Correlation
- **DP-6**: Correlate pose, LiDAR, and telemetry data by timestamp
- **DP-7**: Handle slight timestamp variations (within tolerance)
- **DP-8**: Display synchronized data in the visualization

---

## 6. System Architecture Considerations

### 6.1 Recommended Architecture Patterns

#### 6.1.1 Multi-threading
- Separate thread for UDP data reception
- Separate thread for data processing
- Main thread for UI rendering and interaction
- Use thread-safe queues for data passing

#### 6.1.2 Data Management
- Maintain state for each rover (position, orientation, button states)
- Maintain point cloud buffers with timestamp tracking
- Implement efficient terrain map data structure (e.g., octree, grid)
- Use spatial indexing for terrain updates

#### 6.1.3 Rendering Pipeline
- Use efficient 3D rendering library (OpenGL, Vulkan, or framework like Qt3D, VTK)
- Implement level-of-detail (LOD) for large point clouds
- Use instancing for point rendering
- Implement frustum culling for performance

### 6.2 Technology Stack Recommendations

#### 6.2.1 3D Graphics
- **Option A**: OpenGL with GLFW/SDL for windowing
- **Option B**: Qt with Qt3D or QOpenGLWidget
- **Option C**: VTK (Visualization Toolkit)
- **Option D**: Modern framework (e.g., Dear ImGui + OpenGL)

#### 6.2.2 Networking
- Native UDP sockets (POSIX sockets, or platform-specific)
- Consider async I/O (epoll on Linux, or select/poll)

#### 6.2.3 Language
- C++ (recommended for performance)
- Python (if using frameworks like VTK, PyQt)
- Rust or Go (alternative high-performance options)

---

## 7. Success Criteria

### 7.1 Functional Success
- ✅ All 5 rovers visible and updating in real-time
- ✅ LiDAR point clouds rendering correctly
- ✅ Terrain map building and updating from point clouds
- ✅ Camera controls working smoothly
- ✅ Rover selection and following functional
- ✅ Button commands sending and status updating correctly

### 7.2 Performance Success
- ✅ End-to-end latency < 50ms
- ✅ Frame rate ≥ 20 FPS
- ✅ No UI lag or freezing
- ✅ Runs smoothly on target hardware (ThinkPad T16 Gen 3)

### 7.3 Usability Success
- ✅ Intuitive interface for rover selection
- ✅ Clear status display
- ✅ Easy button control
- ✅ Smooth camera navigation
- ✅ No crashes or data loss

---

## 8. Testing Requirements

### 8.1 Functional Testing
- Test with all 5 rovers running simultaneously
- Test with noise-enabled emulator (default mode)
- Test button command sending and status updates
- Test camera controls and rover following
- Test terrain map accumulation over time

### 8.2 Performance Testing
- Measure end-to-end latency under load
- Monitor frame rate during operation
- Test with maximum point cloud density
- Verify memory usage doesn't grow unbounded

### 8.3 Edge Case Testing
- Test with missing or out-of-order UDP packets
- Test with incomplete LiDAR chunk sequences
- Test rapid rover switching
- Test rapid button toggling

---

## 9. Deliverables

### 9.1 Source Code
- Complete source code with clear structure
- Compilation instructions (Makefile or build script)
- README with setup and usage instructions

### 9.2 Documentation
- Code comments explaining key algorithms
- Architecture overview (optional but recommended)
- Known limitations or issues

### 9.3 Optional Deliverables
- Pre-compiled executable
- Demo video or screenshots
- Performance benchmarks

---

## 10. Constraints & Assumptions

### 10.1 Constraints
- Must run on Linux (Ubuntu 22.04)
- Must use UDP on localhost only
- Must handle 10Hz data rate from 5 rovers
- Must achieve < 50ms latency
- Cannot share problem statement with others

### 10.2 Assumptions
- Rover emulator is provided and working
- Data files are available and extracted
- System has standard graphics capabilities
- Network stack supports UDP sockets
- User has basic familiarity with 3D applications

---

## 11. Future Enhancements (Out of Scope)

The following features are **not required** but could enhance the solution:
- Save/load terrain maps
- Recording and playback of rover sessions
- Multiple camera views (split screen)
- Point cloud filtering and noise reduction
- Advanced terrain visualization (height maps, contours)
- Rover path visualization
- Statistics and analytics dashboard
- Export functionality for terrain data

---

## Appendix A: Rover Emulator Details

### A.1 Running the Emulator
```bash
# Compile emulator
make

# Extract data files
make extract

# Run all 5 rovers (with noise)
make run

# Run all 5 rovers (noiseless, for debugging)
make run-noiseless
```

### A.2 Rover IDs and Ports
| Rover ID | Pose Port | LiDAR Port | Telemetry Port | Command Port | Data File |
|----------|-----------|------------|----------------|--------------|-----------|
| 1        | 9001      | 10001      | 11001          | 8001         | rover1.dat |
| 2        | 9002      | 10002      | 11002          | 8002         | rover2.dat |
| 3        | 9003      | 10003      | 11003          | 8003         | rover3.dat |
| 4        | 9004      | 10004      | 11004          | 8004         | rover4.dat |
| 5        | 9005      | 10005      | 11005          | 8005         | rover5.dat |

---

**End of PRD**

