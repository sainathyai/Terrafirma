# Setup Guide for Rover Visualizer

## Step 2: Build and Test the Application

### Prerequisites

#### Windows (Current System)
1. **CMake** (3.15 or higher)
   - Download from: https://cmake.org/download/
   - Or via Chocolatey: `choco install cmake`

2. **C++ Compiler**
   - **MinGW-w64** (recommended for Windows)
     - Download from: https://www.mingw-w64.org/
     - Or via MSYS2: `pacman -S mingw-w64-x86_64-gcc`
   - **Visual Studio 2019/2022** (alternative)
     - Install "Desktop development with C++" workload

3. **System Libraries**
   - OpenGL (usually included with graphics drivers)
   - GLFW3
     - Download from: https://www.glfw.org/download.html
     - Or build from source
   - GLM
     - Download from: https://github.com/g-truc/glm/releases

#### Linux (Ubuntu 22.04)
```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    libglfw3-dev \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    libglm-dev
```

### Step 3: Set Up Dependencies

#### Option A: Using System Packages (Linux)
Already installed via apt-get above.

#### Option B: Manual Setup (Windows/Linux)

1. **GLAD (OpenGL Loader)**
   - Visit: https://glad.dav1d.de/
   - Settings:
     - Language: C/C++
     - Specification: OpenGL
     - API gl: Version 3.3
     - Profile: Core
   - Generate and download
   - Extract to `third_party/glad/`
   - Structure should be:
     ```
     third_party/glad/
     ├── include/
     │   └── glad/
     │       └── glad.h
     ├── src/
     │   └── glad.c
     └── CMakeLists.txt (create this)
     ```

2. **ImGui**
   ```bash
   cd third_party
   git clone https://github.com/ocornut/imgui.git
   ```

3. **GLM (if not using system package)**
   ```bash
   cd third_party
   git clone https://github.com/g-truc/glm.git
   ```

### Step 4: Build the Project

#### Windows (MinGW)
```powershell
mkdir build
cd build
cmake .. -G "MinGW Makefiles"
mingw32-make
```

#### Windows (Visual Studio)
```powershell
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022"
cmake --build . --config Release
```

#### Linux
```bash
mkdir build
cd build
cmake ..
make -j$(nproc)
```

### Step 5: Run with Rover Emulator

1. **Extract data files:**
   ```bash
   # Linux
   make extract
   
   # Windows (PowerShell)
   # Use 7-Zip or tar command if available
   ```

2. **Build emulator:**
   ```bash
   # Linux
   make
   
   # Windows
   make -f Makefile.windows
   ```

3. **Run emulator:**
   ```bash
   # Linux
   make run
   
   # Windows
   # Run each rover manually or use WSL
   ```

4. **Run visualizer:**
   ```bash
   # Linux
   ./bin/RoverVisualizer
   
   # Windows
   .\bin\RoverVisualizer.exe
   ```

## Troubleshooting

### GLAD Not Found
- Ensure GLAD is in `third_party/glad/`
- Check CMakeLists.txt paths

### ImGui Not Found
- Clone ImGui: `git clone https://github.com/ocornut/imgui.git third_party/imgui`

### OpenGL Errors
- Update graphics drivers
- Check OpenGL version: `glxinfo | grep "OpenGL version"` (Linux)

### Compilation Errors
- Check compiler version (C++17 required)
- Verify all dependencies are installed
- Check CMake output for missing packages

