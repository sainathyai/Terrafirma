# Build Instructions

## Quick Start

### Windows (PowerShell)

1. **Setup dependencies:**
   ```powershell
   .\scripts\setup_dependencies.ps1
   ```

2. **Setup GLAD:**
   - Visit https://glad.dav1d.de/
   - Configure: OpenGL 3.3 Core
   - Download and extract to `third_party/glad/`

3. **Build:**
   ```powershell
   mkdir build
   cd build
   cmake .. -G "MinGW Makefiles"
   mingw32-make
   ```

### Linux

1. **Install dependencies:**
   ```bash
   sudo apt-get update
   sudo apt-get install -y build-essential cmake libglfw3-dev libgl1-mesa-dev libglu1-mesa-dev libglm-dev
   ```

2. **Setup dependencies:**
   ```bash
   chmod +x scripts/setup_dependencies.sh
   ./scripts/setup_dependencies.sh
   ```

3. **Setup GLAD** (same as Windows)

4. **Build:**
   ```bash
   mkdir build
   cd build
   cmake ..
   make -j$(nproc)
   ```

## Running

1. **Extract emulator data:**
   ```bash
   make extract  # Linux
   # Or manually extract .tar.xz files on Windows
   ```

2. **Build emulator:**
   ```bash
   make  # Linux
   # Or: make -f Makefile.windows  # Windows
   ```

3. **Run emulator (in one terminal):**
   ```bash
   make run  # Linux
   # Or run 5 instances manually on Windows
   ```

4. **Run visualizer (in another terminal):**
   ```bash
   ./bin/RoverVisualizer  # Linux
   .\bin\RoverVisualizer.exe  # Windows
   ```

## Troubleshooting

- **GLAD missing:** Download from https://glad.dav1d.de/ and extract to `third_party/glad/`
- **ImGui missing:** Run setup script or `git clone https://github.com/ocornut/imgui.git third_party/imgui`
- **CMake errors:** Check that all dependencies are installed
- **Compilation errors:** Ensure C++17 compiler is available

