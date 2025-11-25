#!/bin/bash
export DISPLAY=:0
export LIBGL_ALWAYS_SOFTWARE=1
export MESA_GL_VERSION_OVERRIDE=4.5
export __GLX_VENDOR_LIBRARY_NAME=mesa
cd "/mnt/c/Users/Sainatha Yatham/Documents/GauntletAI/Week5/TerraFirma/lidar_challenge"
./build_wsl/bin/RoverVisualizer 2>&1 | tee /tmp/vis.log
