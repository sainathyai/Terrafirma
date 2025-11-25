# Rover Visualizer - Ubuntu 22.04 Docker Image
# Supports native display via X11 forwarding

FROM ubuntu:22.04

# Avoid interactive prompts
ENV DEBIAN_FRONTEND=noninteractive

# Install build and runtime dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    libglfw3-dev \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    libglm-dev \
    mesa-utils \
    libgl1-mesa-dri \
    && rm -rf /var/lib/apt/lists/*

# Set working directory
WORKDIR /app

# Copy project files
COPY CMakeLists.txt Makefile ./
COPY src/ ./src/
COPY emulator/ ./emulator/
COPY data/*.tar.xz ./data/
COPY third_party/glad/ ./third_party/glad/

# Clone ImGui and GLM
RUN git clone --depth 1 https://github.com/ocornut/imgui.git third_party/imgui && \
    git clone --depth 1 https://github.com/g-truc/glm.git third_party/glm

# Create ImGui CMakeLists.txt
RUN echo 'cmake_minimum_required(VERSION 3.15)\n\
project(imgui)\n\
file(GLOB IMGUI_SOURCES "*.cpp")\n\
file(GLOB IMGUI_HEADERS "*.h")\n\
set(IMGUI_BACKEND_SOURCES backends/imgui_impl_glfw.cpp backends/imgui_impl_opengl3.cpp)\n\
set(IMGUI_BACKEND_HEADERS backends/imgui_impl_glfw.h backends/imgui_impl_opengl3.h)\n\
add_library(imgui STATIC ${IMGUI_SOURCES} ${IMGUI_HEADERS} ${IMGUI_BACKEND_SOURCES} ${IMGUI_BACKEND_HEADERS})\n\
target_include_directories(imgui PUBLIC . ${CMAKE_CURRENT_SOURCE_DIR}/backends)\n' > third_party/imgui/CMakeLists.txt

# Extract data files
RUN cd data && for f in *.tar.xz; do tar -xJf "$f"; done

# Build visualizer
RUN mkdir -p build && cd build && \
    cmake .. -DCMAKE_BUILD_TYPE=Release && \
    make -j$(nproc)

# Build emulator
RUN g++ -O2 -o rover_emulator emulator/rover_emulator.cpp -lpthread

# Create run script
RUN echo '#!/bin/bash\n\
for i in 1 2 3 4 5; do ./rover_emulator $i & done\n\
sleep 1\n\
./build/bin/RoverVisualizer "$@"\n\
pkill -P $$ || true\n' > run.sh && chmod +x run.sh

# Default command
CMD ["./run.sh"]
