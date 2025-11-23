# Build and Test Instructions

## Quick Start (WSL)

```bash
# 1. Navigate to project in WSL
cd /mnt/c/Users/Sainatha\ Yatham/Documents/GauntletAI/Week5/TerraFirma/lidar_challenge

# 2. Run quick test (installs deps and builds)
chmod +x scripts/quick_test.sh
./scripts/quick_test.sh

# 3. Extract data and build emulator
make extract
make

# 4. Test (in separate terminals)
# Terminal 1:
make run

# Terminal 2:
cd build
./bin/RoverVisualizer
```

## Docker (Ubuntu Container)

```bash
# 1. Start Docker Desktop

# 2. Build image
docker build -t rover-visualizer .

# 3. Run container
docker run -it --rm -v "$(pwd):/workspace" -w /workspace --network host rover-visualizer

# 4. Inside container, test
cd build
./bin/RoverVisualizer
```

## Manual Setup

See `SETUP_AND_TEST.md` for detailed instructions.

