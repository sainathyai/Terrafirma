#!/bin/bash
# Setup script for dependencies (Linux)

set -e

echo "Setting up dependencies..."

# Create third_party directory
mkdir -p third_party
cd third_party

# Clone ImGui
if [ ! -d "imgui" ]; then
    echo "Cloning ImGui..."
    git clone https://github.com/ocornut/imgui.git
else
    echo "ImGui already exists"
fi

# Clone GLM (if not using system package)
if [ ! -d "glm" ]; then
    echo "Cloning GLM..."
    git clone https://github.com/g-truc/glm.git
else
    echo "GLM already exists"
fi

# GLAD setup instructions
echo ""
echo "GLAD Setup Required:"
echo "1. Visit https://glad.dav1d.de/"
echo "2. Configure:"
echo "   - Language: C/C++"
echo "   - Specification: OpenGL"
echo "   - API gl: Version 3.3"
echo "   - Profile: Core"
echo "3. Generate and download"
echo "4. Extract to third_party/glad/"
echo "5. Ensure structure:"
echo "   third_party/glad/"
echo "   ├── include/glad/glad.h"
echo "   └── src/glad.c"

cd ..

echo ""
echo "Dependencies setup complete!"
echo "Next: Run 'mkdir build && cd build && cmake .. && make'"

