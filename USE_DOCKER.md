# Use Docker Instead - No WSL Setup Needed!

Since WSL installation is stuck, let's use Docker which is already set up and working.

## Quick Start with Docker

### Step 1: Make sure Docker Desktop is running
- Check system tray for Docker icon
- If not running, start Docker Desktop

### Step 2: Build and Run

From **Windows PowerShell** (not WSL):

```powershell
# Navigate to project
cd "C:\Users\Sainatha Yatham\Documents\GauntletAI\Week5\TerraFirma\lidar_challenge"

# Build Docker image (this will take a few minutes first time)
docker build -t rover-visualizer .

# Run container with your project mounted
docker run -it --rm `
  -v "${PWD}:/workspace" `
  -w /workspace `
  --network host `
  rover-visualizer
```

### Step 3: Inside Docker Container

Once inside, you're already in `/workspace`:

```bash
# Build is already done, but verify:
cd build
ls -la bin/

# Extract data
make extract

# Build emulator
make

# Test emulator (in one terminal)
make run

# In another Docker terminal, run visualizer
cd build
./bin/RoverVisualizer
```

## Alternative: Use Docker Compose

```powershell
# Build
docker-compose build

# Run
docker-compose run --rm rover-visualizer
```

## Why Docker is Better Here

- ✅ No WSL installation needed
- ✅ Already configured
- ✅ Isolated environment
- ✅ Works immediately
- ✅ Same Ubuntu 22.04 environment

