# Setup and Test Guide

## Step 1: Start Docker Desktop

1. Open Docker Desktop application
2. Wait for it to fully start (whale icon in system tray)
3. Verify: `docker ps` should work

## Step 2: Setup in WSL

### Option A: Direct WSL Setup (Recommended for Testing)

1. **Open WSL Ubuntu terminal**

2. **Navigate to project:**
   ```bash
   cd /mnt/c/Users/Sainatha\ Yatham/Documents/GauntletAI/Week5/TerraFirma/lidar_challenge
   ```

3. **Install dependencies:**
   ```bash
   sudo apt-get update
   sudo apt-get install -y build-essential cmake git libglfw3-dev libgl1-mesa-dev libglu1-mesa-dev libglm-dev xz-utils
   ```

4. **Setup third-party libraries:**
   ```bash
   mkdir -p third_party
   cd third_party
   git clone https://github.com/ocornut/imgui.git
   git clone https://github.com/g-truc/glm.git
   cd ..
   ```

5. **Build project:**
   ```bash
   mkdir -p build
   cd build
   cmake ..
   make -j$(nproc)
   ```

6. **Test build:**
   ```bash
   ls -la bin/RoverVisualizer
   ```

## Step 3: Test in Docker Container

### Build Docker Image

```bash
# Make sure Docker Desktop is running
docker build -t rover-visualizer .
```

### Run Container

```bash
docker run -it --rm \
  -v "$(pwd):/workspace" \
  -w /workspace \
  --network host \
  rover-visualizer \
  /bin/bash
```

### Inside Container

```bash
# Build is already done, but you can rebuild:
cd build
cmake ..
make -j$(nproc)

# Extract data
make extract

# Build emulator
make

# Test emulator (in one terminal)
make run

# In another terminal, run visualizer
cd build
./bin/RoverVisualizer
```

## Step 4: Full Test

### Terminal 1: Run Emulator
```bash
cd /workspace
make run
```

### Terminal 2: Run Visualizer
```bash
cd /workspace/build
./bin/RoverVisualizer
```

## Quick Test Script

Create and run:
```bash
chmod +x scripts/test_build.sh
./scripts/test_build.sh
```

## Troubleshooting

### Docker not running
- Start Docker Desktop
- Wait for it to fully initialize
- Check: `docker ps`

### Build errors
- Check all dependencies installed
- Verify CMake version: `cmake --version`
- Check compiler: `g++ --version`

### GLAD not found
- Code now supports system OpenGL loader (no GLAD needed)
- Or download from https://glad.dav1d.de/ if preferred

### X11/Display errors (WSL)
- Install X server: `sudo apt-get install x11-apps`
- Or use WSLg (Windows 11)

