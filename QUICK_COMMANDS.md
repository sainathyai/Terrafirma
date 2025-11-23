# Quick Commands Reference

## WSL (Recommended)

```bash
# Navigate (note the quotes for space in path)
cd "/mnt/c/Users/Sainatha Yatham/Documents/GauntletAI/Week5/TerraFirma/lidar_challenge"

# Quick setup and build
chmod +x scripts/quick_test.sh
./scripts/quick_test.sh

# Extract data
make extract

# Build emulator
make

# Run emulator (Terminal 1)
make run

# Run visualizer (Terminal 2)
cd build
./bin/RoverVisualizer
```

## Docker (From Windows PowerShell)

```powershell
# Navigate to project
cd "C:\Users\Sainatha Yatham\Documents\GauntletAI\Week5\TerraFirma\lidar_challenge"

# Build and run
.\scripts\run_in_docker.ps1

# Or manually:
docker build -t rover-visualizer .
docker run -it --rm -v "${PWD}:/workspace" -w /workspace --network host rover-visualizer
```

## Inside Docker Container

```bash
# You're already in /workspace
cd build
cmake ..
make -j$(nproc)
make extract
make
./bin/RoverVisualizer
```

## Troubleshooting Path Issues

If path has spaces, always use quotes:
- WSL: `cd "/mnt/c/Users/Sainatha Yatham/..."`
- Docker: Use `-v` flag with quotes: `-v "C:\Users\Sainatha Yatham\...:/workspace"`

