# Rover Visualizer

Real-time 3D visualization for autonomous rover LiDAR data streams.

## Key Features

- **Live 3D Point Clouds** - Visualize LiDAR scans from 5 rovers simultaneously
- **Terrain Mapping** - Automatic surface mesh generation from point data
- **Multi-Rover Tracking** - Color-coded rovers with position/orientation display
- **Full 3D Camera** - Orbit, pan, zoom from any angle
- **Follow Mode** - Camera follows selected rover
- **Web Interface** - Browser-based 3D view (Three.js)

## Quick Start (Ubuntu)

```bash
# Install dependencies
./install.sh

# Build
./build.sh

# Run
./run.sh
```

## Controls

| Input | Action |
|-------|--------|
| **Left Mouse** | Rotate view |
| **Right Mouse** | Pan |
| **Scroll** | Zoom |
| **1-5** | Select rover |
| **F** | Fit all in view |
| **R** | Reset camera |
| **G** | Toggle grid |

## Web UI

Open in browser after starting:
- `http://localhost:8082` - Three.js 3D view

## Requirements

- Ubuntu 22.04
- OpenGL 3.3+
- ~500MB disk space
