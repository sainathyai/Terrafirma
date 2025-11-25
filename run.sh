#!/bin/bash
# Run Script for Rover Visualizer
# Launches the emulator and visualizer together

set -e

# Get the script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# Configuration
NUM_ROVERS=5
NO_NOISE=""
DEBUG_MODE=""
LOOP_MODE="--loop"

# Parse arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        --no-noise)
            NO_NOISE="--no-noise"
            shift
            ;;
        --debug|-d)
            DEBUG_MODE="--debug"
            shift
            ;;
        --no-loop)
            LOOP_MODE=""
            shift
            ;;
        --rovers)
            NUM_ROVERS="$2"
            shift 2
            ;;
        --help|-h)
            echo "Usage: $0 [OPTIONS]"
            echo ""
            echo "Options:"
            echo "  --no-noise    Run emulator without sensor noise (for debugging)"
            echo "  --debug, -d   Enable debug mode in visualizer"
            echo "  --no-loop     Don't loop emulator data (exit when data ends)"
            echo "  --rovers N    Number of rovers to simulate (default: 5)"
            echo "  --help, -h    Show this help message"
            exit 0
            ;;
        *)
            echo "Unknown option: $1"
            exit 1
            ;;
    esac
done

# Check if built
if [ ! -f "build/bin/RoverVisualizer" ]; then
    echo "Error: Visualizer not built. Run ./build.sh first"
    exit 1
fi

if [ ! -f "rover_emulator" ]; then
    echo "Error: Emulator not built. Run ./build.sh first"
    exit 1
fi

# Check for display
if [ -z "$DISPLAY" ]; then
    echo "Warning: No DISPLAY environment variable set."
    echo "If running over SSH, use: ssh -X user@host"
    echo "Or set: export DISPLAY=:0"
    echo ""
fi

echo "=========================================="
echo "  Rover Visualizer - Starting"
echo "=========================================="
echo "Rovers: $NUM_ROVERS"
[ -n "$NO_NOISE" ] && echo "Mode: No noise (debug)"
[ -n "$DEBUG_MODE" ] && echo "Debug: Enabled"
echo ""

# Store PIDs for cleanup
EMULATOR_PIDS=()

# Cleanup function
cleanup() {
    echo ""
    echo "Shutting down..."
    for pid in "${EMULATOR_PIDS[@]}"; do
        if kill -0 "$pid" 2>/dev/null; then
            kill "$pid" 2>/dev/null || true
        fi
    done
    wait 2>/dev/null || true
    echo "Done."
}

# Set up trap for cleanup
trap cleanup EXIT INT TERM

# Start emulators in background
echo "Starting $NUM_ROVERS rover emulators..."
for i in $(seq 1 $NUM_ROVERS); do
    ./rover_emulator $i $NO_NOISE $LOOP_MODE &
    EMULATOR_PIDS+=($!)
    echo "  Rover $i started (PID: ${EMULATOR_PIDS[-1]})"
done

# Wait a moment for emulators to initialize
sleep 1

echo ""
echo "Starting visualizer..."
echo "=========================================="
echo ""

# Run the visualizer (foreground)
./build/bin/RoverVisualizer $DEBUG_MODE

echo ""
echo "Visualizer closed."

