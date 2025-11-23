# Data Analysis: Direct File Reading vs UDP Sockets

## Current Situation

### Data Files Available
- **Location**: `data/` folder
- **Format**: Compressed archives (`.tar.xz` files)
  - `rover1.dat.tar.xz` (~35 MB)
  - `rover2.dat.tar.xz` (~83 MB)
  - `rover3.dat.tar.xz` (~35 MB)
  - `rover4.dat.tar.xz` (~34 MB)
  - `rover5.dat.tar.xz` (~35 MB)

### Data Format (from emulator code)
The `.dat` files contain **text-based data** in the following format:
```
posX,posY,posZ,rotX,rotY,rotZ; x1,y1,z1; x2,y2,z2; x3,y3,z3; ...
```

Each line represents:
- **Pose data**: 6 comma-separated floats (position X,Y,Z and rotation X,Y,Z in degrees)
- **LiDAR points**: Semicolon-separated list of 3D points (x,y,z coordinates)
- **Rate**: The emulator reads at 10Hz (one line per 100ms)

## Answer: Do We Need Sockets?

### **YES, you still need UDP sockets** for the following reasons:

#### 1. **Challenge Requirements**
The challenge explicitly states:
- "All data exchange should occur via UDP on localhost"
- The emulator is designed to stream data via UDP at 10Hz
- Button commands must be sent via UDP to control rovers

#### 2. **Real-time Simulation**
The emulator (`rover_emulator.cpp`) does the following:
- Reads data from `.dat` files line by line
- **Streams it over UDP** at 10Hz (real-time rate)
- Adds simulated noise (unless `--no-noise` flag is used)
- Handles button command reception via UDP
- Sends button telemetry back via UDP

#### 3. **Button Control Requirement**
- Your application needs to **send button commands** to rovers
- This requires UDP sockets to send commands to ports `8000 + RoverID`
- The emulator listens on these ports and updates button states
- Button telemetry comes back via UDP on ports `11000 + RoverID`

#### 4. **Data Flow Architecture**
```
Rover Emulator (reads .dat files)
    ↓
Streams via UDP (10Hz)
    ↓
Your Application (receives via UDP)
    ↓
Sends button commands via UDP
    ↓
Rover Emulator (receives commands)
```

## Alternative Approach (NOT Recommended)

### Could You Read Files Directly?
**Technically yes**, but it would:
- ❌ Violate the challenge requirements (UDP requirement)
- ❌ Miss the real-time streaming aspect (10Hz rate)
- ❌ Not support button commands (no way to control rovers)
- ❌ Not test the actual system architecture
- ❌ Not handle the noise simulation properly
- ❌ Not match the evaluation criteria

### If You Wanted to Read Files Directly:
You would need to:
1. Extract the `.tar.xz` files to get `.dat` files
2. Parse the text format: `posX,posY,posZ,rotX,rotY,rotZ; x1,y1,z1; ...`
3. Simulate the 10Hz rate yourself (read one line every 100ms)
4. **But you still couldn't send button commands!**

## Recommendation

### **Use UDP Sockets as Required**

1. **Run the rover emulator** (it reads the `.dat` files and streams via UDP)
2. **Your application connects via UDP** to receive:
   - Pose data (ports 9001-9005)
   - LiDAR data (ports 10001-10005)
   - Button telemetry (ports 11001-11005)
3. **Your application sends via UDP**:
   - Button commands (ports 8001-8005)

### Setup Steps:
```bash
# 1. Extract data files
make extract

# 2. Compile emulator
make

# 3. Run all 5 rovers (they read .dat files and stream via UDP)
make run

# 4. Your application connects to UDP ports and receives data
```

## Data File Format Details

### Line Format Example:
```
10.5,20.3,5.2,0.0,0.0,45.0; 11.2,21.1,5.3; 12.1,22.0,5.4; 13.0,23.0,5.5; ...
```
- **Pose**: `10.5,20.3,5.2,0.0,0.0,45.0` = (X=10.5, Y=20.3, Z=5.2, Roll=0°, Pitch=0°, Yaw=45°)
- **Points**: `11.2,21.1,5.3` = (x=11.2, y=21.1, z=5.3)

### What the Emulator Does:
1. Opens `data/rover1.dat` (after extraction)
2. Reads line by line
3. Parses pose and LiDAR points
4. Optionally adds noise (normal distribution, σ=0.5)
5. Sends via UDP at 10Hz:
   - PosePacket (32 bytes) to port 9001
   - LidarPacket chunks (variable size) to port 10001
   - VehicleTelem (9 bytes) to port 11001
6. Listens for button commands on port 8001

## Conclusion

**You MUST use UDP sockets** because:
1. ✅ Challenge requirement
2. ✅ Button control functionality
3. ✅ Real-time streaming simulation
4. ✅ Proper system architecture
5. ✅ Evaluation criteria compliance

The `.dat` files are **input to the emulator**, not to your application. Your application receives data **from the emulator via UDP**.

