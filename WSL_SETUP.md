# WSL Setup Instructions

## Quick Setup in WSL

1. **Open WSL terminal** (Ubuntu)

2. **Navigate to project:**
   ```bash
   cd /mnt/c/Users/Sainatha\ Yatham/Documents/GauntletAI/Week5/TerraFirma/lidar_challenge
   ```

3. **Run setup script:**
   ```bash
   chmod +x scripts/setup_wsl.sh
   ./scripts/setup_wsl.sh
   ```

4. **Build project:**
   ```bash
   chmod +x scripts/test_build.sh
   ./scripts/test_build.sh
   ```

5. **Extract data and test:**
   ```bash
   make extract
   make
   ```

## Docker Setup (Ubuntu Container)

### Build Docker Image

```bash
docker build -t rover-visualizer .
```

### Run Container

```bash
docker run -it --rm \
  -v "$(pwd):/workspace" \
  -w /workspace \
  --network host \
  rover-visualizer
```

### Or use docker-compose

```bash
docker-compose build
docker-compose run --rm rover-visualizer
```

### Test in Container

Once inside container:
```bash
cd build
./bin/RoverVisualizer
```

