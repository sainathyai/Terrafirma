# Quick Start Guide

## Current Status

✅ All code implemented (24 PRs complete)
⚠️ Dependencies need to be set up
⚠️ CMake not detected on system

## Step 2: Build and Test - Setup Required

### Install CMake (Windows)

**Option 1: Download Installer**
1. Visit: https://cmake.org/download/
2. Download Windows x64 Installer
3. Run installer
4. Select "Add CMake to system PATH" during installation

**Option 2: Chocolatey (if installed)**
```powershell
choco install cmake
```

**Option 3: Winget (Windows 11)**
```powershell
winget install Kitware.CMake
```

### Install C++ Compiler

**Option 1: MinGW-w64 (Recommended)**
1. Download from: https://www.mingw-w64.org/downloads/
2. Or use MSYS2: https://www.msys2.org/
3. Install and add to PATH

**Option 2: Visual Studio**
1. Install Visual Studio 2022
2. Select "Desktop development with C++" workload
3. Includes CMake support

### Install GLFW

**Windows:**
- Download pre-built binaries: https://www.glfw.org/download.html
- Or build from source

**Linux:**
```bash
sudo apt-get install libglfw3-dev
```

## Step 3: Set Up Dependencies

### Automated Setup (After CMake is installed)

```powershell
# Clone ImGui and GLM
.\scripts\setup_dependencies.ps1
```

### Manual Setup

1. **ImGui:**
   ```powershell
   cd third_party
   git clone https://github.com/ocornut/imgui.git
   ```

2. **GLM:**
   ```powershell
   git clone https://github.com/g-truc/glm.git
   ```

3. **GLAD (Required):**
   - Visit: https://glad.dav1d.de/
   - Configure:
     - Language: C/C++
     - Specification: OpenGL
     - API gl: Version 3.3
     - Profile: Core
   - Generate and download
   - Extract to `third_party/glad/`
   - Structure:
     ```
     third_party/glad/
     ├── include/
     │   └── glad/
     │       └── glad.h
     └── src/
         └── glad.c
     ```

## Step 4: Build

### After CMake is installed:

**Windows (MinGW):**
```powershell
cd build
cmake .. -G "MinGW Makefiles"
mingw32-make
```

**Windows (Visual Studio):**
```powershell
cd build
cmake .. -G "Visual Studio 17 2022"
cmake --build . --config Release
```

**Linux:**
```bash
cd build
cmake ..
make -j$(nproc)
```

## Step 5: Run with Emulator

### Extract Data Files

**Linux:**
```bash
make extract
```

**Windows:**
- Use 7-Zip or WinRAR to extract `.tar.xz` files
- Or use WSL: `tar -xJf data/rover1.dat.tar.xz -C data/`

### Build Emulator

**Linux:**
```bash
make
```

**Windows:**
```powershell
make -f Makefile.windows
# Or manually:
g++ -std=c++17 emulator/rover_emulator_windows.cpp -o rover_emulator.exe -lws2_32
```

### Run Emulator

**Linux:**
```bash
make run
```

**Windows:**
- Run 5 instances manually:
  ```powershell
  .\rover_emulator.exe 1
  .\rover_emulator.exe 2
  # ... etc
  ```
- Or use WSL for easier setup

### Run Visualizer

```powershell
.\bin\RoverVisualizer.exe
```

## Alternative: Use WSL (Easier on Windows)

1. Install WSL: `wsl --install`
2. In WSL terminal:
   ```bash
   cd /mnt/c/Users/YourName/Documents/GauntletAI/Week5/TerraFirma/lidar_challenge
   sudo apt-get update
   sudo apt-get install -y build-essential cmake libglfw3-dev libgl1-mesa-dev libglu1-mesa-dev libglm-dev
   ./scripts/setup_dependencies.sh
   # Setup GLAD manually
   mkdir build && cd build
   cmake ..
   make
   ```

## Next Steps

1. ✅ Install CMake
2. ✅ Install C++ compiler (MinGW or Visual Studio)
3. ✅ Run setup script for ImGui/GLM
4. ✅ Download and setup GLAD
5. ✅ Build project
6. ✅ Extract emulator data
7. ✅ Build and run emulator
8. ✅ Run visualizer

## Verification

Check if CMake is installed:
```powershell
cmake --version
```

If it works, proceed with build steps above!

