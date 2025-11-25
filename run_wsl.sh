#!/bin/bash
# Run script for WSL with software rendering

export DISPLAY=:0
export LIBGL_ALWAYS_SOFTWARE=1

# Navigate to project directory
cd "$(dirname "$0")"

echo "Starting Rover Visualizer..."
echo "Working directory: $(pwd)"

# Start emulators with looping enabled
echo "Starting 5 rover emulators (with loop)..."
./rover_emulator 1 --no-noise --loop &
./rover_emulator 2 --no-noise --loop &
./rover_emulator 3 --no-noise --loop &
./rover_emulator 4 --no-noise --loop &
./rover_emulator 5 --no-noise --loop &

sleep 2

echo "Starting visualizer..."
echo "A window should appear shortly..."

# Run visualizer
./build/bin/RoverVisualizer

# Cleanup
pkill -f rover_emulator 2>/dev/null

