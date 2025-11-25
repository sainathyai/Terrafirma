cmake_minimum_required(VERSION 3.20)
project(RoverVisualizer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Find packages
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm QUIET)

# GLAD (OpenGL loader)
# Option 1: Use GLAD if available
if(EXISTS ${CMAKE_SOURCE_DIR}/third_party/glad/include/glad/glad.h)
    if(EXISTS ${CMAKE_SOURCE_DIR}/third_party/glad/CMakeLists.txt)
        add_subdirectory(third_party/glad)
        set(USE_GLAD TRUE)
    else()
        message(WARNING "GLAD found but CMakeLists.txt missing. Creating it...")
        # GLAD will be handled manually below
        set(USE_GLAD TRUE)
        set(GLAD_MANUAL TRUE)
    endif()
# Option 2: Use system OpenGL loader (GLFW provides one)
else()
    message(STATUS "GLAD not found, using GLFW's OpenGL loader")
    set(USE_GLAD FALSE)
    # We'll use GLFW's built-in loader
endif()

# GLM fallback
if(NOT glm_FOUND)
    message(STATUS "GLM not found via find_package, using bundled version")
    add_subdirectory(third_party/glm)
endif()

# ImGui
if(EXISTS ${CMAKE_SOURCE_DIR}/third_party/imgui)
    add_subdirectory(third_party/imgui)
    set(IMGUI_AVAILABLE TRUE)
else()
    message(WARNING "ImGui not found. Please clone it to third_party/imgui")
    message(STATUS "Run: git submodule add https://github.com/ocornut/imgui.git third_party/imgui")
    set(IMGUI_AVAILABLE FALSE)
endif()

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/third_party
)

# Source files
file(GLOB_RECURSE SOURCES
    "src/*.cpp"
    "src/*.h"
)

# Executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Link libraries
target_link_libraries(${PROJECT_NAME}
    PRIVATE
    OpenGL::GL
    glfw
    ${CMAKE_DL_LIBS}
)

# GLAD linking
if(TARGET glad)
    target_link_libraries(${PROJECT_NAME} PRIVATE glad)
    target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/third_party/glad/include)
    target_compile_definitions(${PROJECT_NAME} PRIVATE USE_GLAD)
elseif(GLAD_MANUAL)
    # Manual GLAD setup (if CMakeLists.txt doesn't exist)
    target_sources(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/third_party/glad/src/glad.c)
    target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/third_party/glad/include)
    target_compile_definitions(${PROJECT_NAME} PRIVATE USE_GLAD)
else()
    # Use GLFW's OpenGL loader - we'll modify code to use glfwGetProcAddress directly
    target_compile_definitions(${PROJECT_NAME} PRIVATE USE_GLFW_LOADER)
endif()

# ImGui linking
if(TARGET imgui)
    target_link_libraries(${PROJECT_NAME} PRIVATE imgui)
    target_compile_definitions(${PROJECT_NAME} PRIVATE IMGUI_IMPL_OPENGL_LOADER_GLAD)
    target_compile_definitions(${PROJECT_NAME} PRIVATE IMGUI_AVAILABLE)
endif()

# Compiler options
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Platform-specific
if(UNIX AND NOT APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE pthread)
endif()

# Web server needs network libraries
if(UNIX)
    target_link_libraries(${PROJECT_NAME} PRIVATE)
endif()

