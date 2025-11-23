FROM ubuntu:22.04

# Avoid interactive prompts
ENV DEBIAN_FRONTEND=noninteractive

# Install build dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    libglfw3-dev \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    libglm-dev \
    xz-utils \
    && rm -rf /var/lib/apt/lists/*

# Set working directory
WORKDIR /workspace

# Copy project files
COPY . .

# Setup dependencies
RUN mkdir -p third_party && \
    cd third_party && \
    git clone https://github.com/ocornut/imgui.git && \
    git clone https://github.com/g-truc/glm.git

# Note: GLAD needs to be downloaded manually or provided
# For now, we'll use system OpenGL loader

# Build the project
RUN mkdir -p build && \
    cd build && \
    cmake .. && \
    make -j$(nproc)

# Build emulator
RUN make extract && \
    make

# Default command
CMD ["/bin/bash"]

