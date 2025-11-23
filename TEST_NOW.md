# Quick Test Instructions

## Docker Engine Not Ready

Docker Desktop process is running, but the engine isn't accessible yet. Try these steps:

### Step 1: Ensure Docker Desktop is Fully Started

1. **Open Docker Desktop application** (not just check if process exists)
2. **Wait for it to show "Docker Desktop is running"** in the UI
3. **Check for any error messages** in Docker Desktop

### Step 2: Restart Docker Desktop (if needed)

1. Right-click Docker icon in system tray
2. Click "Quit Docker Desktop"
3. Wait 10 seconds
4. Start Docker Desktop again
5. Wait 30-60 seconds for full startup

### Step 3: Verify Docker is Working

Once Docker Desktop shows it's running, test:

```powershell
docker ps
```

Should return an empty list (no error).

### Step 4: Build

```powershell
cd "C:\Users\Sainatha Yatham\Documents\GauntletAI\Week5\TerraFirma\lidar_challenge"
docker build -t rover-visualizer .
```

### Step 5: Run Container

```powershell
docker run -it --rm -v "${PWD}:/workspace" -w /workspace --network host rover-visualizer
```

### Step 6: Inside Container - Test Build

```bash
# You're already in /workspace
cd build
ls -la bin/  # Check if executable exists

# If not built yet:
cmake ..
make -j$(nproc)

# Extract data
make extract

# Build emulator  
make

# Test emulator (Terminal 1)
make run

# Test visualizer (Terminal 2 - new docker run)
docker run -it --rm -v "/mnt/c/Users/Sainatha Yatham/Documents/GauntletAI/Week5/TerraFirma/lidar_challenge:/workspace" -w /workspace --network host rover-visualizer
cd build
./bin/RoverVisualizer
```

## Alternative: Test Build First

If you want to test the build without running:

```powershell
docker run -it --rm -v "${PWD}:/workspace" -w /workspace rover-visualizer bash -c "cd build && ls -la bin/"
```

