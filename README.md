# Rover Visualizer

A real-time 3D visualization application for monitoring and controlling autonomous rovers using LiDAR data streams.

![Ubuntu 22.04](https://img.shields.io/badge/Ubuntu-22.04-orange)
![OpenGL](https://img.shields.io/badge/OpenGL-4.x-blue)
![C++20](https://img.shields.io/badge/C++-20-blue)

## Features

- **3D Visualization**: Real-time rendering of rover positions and LiDAR point clouds
- **Terrain Mapping**: Persistent terrain surface built from incoming LiDAR data
- **Multi-Rover Support**: Monitor and control up to 5 rovers simultaneously
- **Full 3D Camera**: Arcball rotation, pan, zoom - view from any angle
- **Web UI**: Browser-based visualization on ports 8080, 8081, 8082
- **Command Interface**: Control rover buttons (0-3) via ImGui UI
- **Reference Grid**: 3D ground plane grid for spatial reference
- **Color-coded Rovers**: Each rover has a distinct color (Red, Green, Blue, Yellow, Magenta)

## Quick Start (Ubuntu 22.04)

### 1. Install Dependencies
```bash
chmod +x install.sh build.sh run.sh
./install.sh
```

### 2. Build
```bash
./build.sh
```

### 3. Run
```bash
./run.sh
```

The visualizer window will open with a top-down view showing all 5 rovers.

## Controls

| Input | Action |
|-------|--------|
| **Left Mouse Drag** | Rotate camera (3D orbit) |
| **Right Mouse Drag** | Pan camera |
| **Scroll Wheel** | Zoom in/out |
| **WASD** | Move camera |
| **Q/E** | Move camera up/down |
| **1-5** | Select rover |
| **R** | Reset camera to top-down view |
| **F** | Fit all rovers in view |
| **G** | Toggle reference grid |
| **T** | Toggle wireframe terrain |
| **ESC** | Exit |

## Web UI Access

The application starts three web servers:

| Port | Description |
|------|-------------|
| `http://localhost:8080` | Frame streaming UI (video feed) |
| `http://localhost:8081` | WebGL data streaming |
| `http://localhost:8082` | Three.js 3D visualization |

Open `web_ui_3d.html` in a browser for the Three.js web interface.

## Command Line Options

```bash
./run.sh [OPTIONS]

Options:
  --no-noise    Run emulator without sensor noise (debugging)
  --debug, -d   Enable verbose logging
  --no-loop     Don't loop data (exit when data ends)
  --rovers N    Number of rovers to simulate (default: 5)
  --help, -h    Show help
```

## Manual Installation

```bash
# Install system packages
sudo apt-get update
sudo apt-get install -y build-essential cmake git \
    libglfw3-dev libgl1-mesa-dev libglu1-mesa-dev libglm-dev

# Clone third-party libraries (if not present)
git clone --depth 1 https://github.com/ocornut/imgui.git third_party/imgui
git clone --depth 1 https://github.com/g-truc/glm.git third_party/glm

# Extract data files
cd data && for f in *.tar.xz; do tar -xJf "$f"; done && cd ..

# Build
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
cd ..

# Build emulator
g++ -O2 -o rover_emulator emulator/rover_emulator.cpp -lpthread
```

## Running on WSL (Windows Subsystem for Linux)

For WSL users with an X server (VcXsrv, WSLg, etc.):

```bash
# Set display
export DISPLAY=:0

# Run
./run.sh
```

If you see OpenGL errors, the application will fall back to headless mode with web UI only.

## Docker (Alternative)

```bash
# Build container
docker build -t rover-visualizer .

# Run with display forwarding
docker run -it --rm \
    -e DISPLAY=$DISPLAY \
    -v /tmp/.X11-unix:/tmp/.X11-unix \
    -p 8080:8080 -p 8081:8081 -p 8082:8082 \
    rover-visualizer
```

## Project Structure

```
├── src/                    # Application source code
│   ├── core/              # Main application logic
│   ├── data/              # Data structures (point cloud, terrain)
│   ├── input/             # Mouse/keyboard handling
│   ├── network/           # UDP communication
│   ├── renderer/          # OpenGL rendering
│   ├── ui/                # ImGui interface
│   └── web/               # Web server for browser UI
├── emulator/              # Rover emulator source
├── third_party/           # Dependencies (ImGui, GLM, GLAD)
├── data/                  # Rover telemetry data files
├── web_ui_3d.html        # Three.js web interface
├── install.sh            # Dependency installation
├── build.sh              # Build script
└── run.sh                # Run application
```

## Network Protocol

All communication uses UDP on localhost:

| Port | Description |
|------|-------------|
| `9000 + RoverID` | Pose data (position/orientation) |
| `10000 + RoverID` | LiDAR point cloud data |
| `11000 + RoverID` | Button telemetry output |
| `8000 + RoverID` | Button command input |

Data is transmitted at **10 Hz**.

## Troubleshooting

### No window appears
- Check if `DISPLAY` is set: `echo $DISPLAY`
- For WSL: ensure X server is running (VcXsrv, WSLg)
- The app will fall back to headless mode - use web UI at `http://localhost:8082`

### OpenGL errors
- The app tries OpenGL 4.5 → 4.3 → 4.1 → 3.3 automatically
- Mesa software rendering is supported

### Rovers not visible
- Press **F** to fit all rovers in view
- Rovers are rendered as colored boxes at their positions

### Build errors
```bash
# Clean rebuild
rm -rf build
./build.sh
```

## Requirements

- Ubuntu 22.04 (or compatible Linux)
- OpenGL 3.3+ capable GPU (or software rendering)
- ~500MB disk space (including data files)

## License

See individual library licenses in `third_party/`.
