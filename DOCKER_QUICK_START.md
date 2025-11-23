# Docker Quick Start

## Important: Docker vs WSL

- **WSL** has access to `/mnt/c/` (Windows filesystem)
- **Docker containers** need volumes mounted explicitly

## Option 1: Use WSL (Easier)

Open **WSL Ubuntu** (not Docker), then:

```bash
cd "/mnt/c/Users/Sainatha Yatham/Documents/GauntletAI/Week5/TerraFirma/lidar_challenge"
./scripts/quick_test.sh
```

## Option 2: Use Docker with Volume Mount

### From Windows PowerShell:

```powershell
# Navigate to project
cd "C:\Users\Sainatha Yatham\Documents\GauntletAI\Week5\TerraFirma\lidar_challenge"

# Build Docker image
docker build -t rover-visualizer .

# Run with volume mount
docker run -it --rm `
  -v "${PWD}:/workspace" `
  -w /workspace `
  --network host `
  rover-visualizer
```

### Inside Docker Container:

Once inside, you're already in `/workspace`:

```bash
# Build is already done, but you can rebuild:
cd build
cmake ..
make -j$(nproc)

# Extract data
make extract

# Build emulator
make
```

## Option 3: Copy Files into Container

If you're already in a container:

```bash
# Exit container first
exit

# Then from Windows, copy files:
docker cp "C:\Users\Sainatha Yatham\Documents\GauntletAI\Week5\TerraFirma\lidar_challenge" container_name:/workspace
```

## Recommended: Use WSL

For testing, WSL is easier because it has direct access to Windows filesystem.

