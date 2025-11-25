cmake_minimum_required(VERSION 3.15)
project(glad)

# GLAD is a header-only library with one source file
set(GLAD_SOURCES
    src/glad.c
)

set(GLAD_HEADERS
    include/glad/glad.h
    include/KHR/khrplatform.h
)

# Create static library
add_library(glad STATIC ${GLAD_SOURCES} ${GLAD_HEADERS})

# Include directories
target_include_directories(glad PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Set C standard (GLAD is C code)
set_target_properties(glad PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
)

# Link OpenGL (GLAD needs it)
find_package(OpenGL REQUIRED)
target_link_libraries(glad PUBLIC OpenGL::GL)

