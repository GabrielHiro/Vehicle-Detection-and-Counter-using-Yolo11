cmake_minimum_required(VERSION 3.16)
project(VehicleDetectionCounter)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Optimization flags
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG -march=native")

# Find required packages
find_package(OpenCV REQUIRED)
find_package(PkgConfig REQUIRED)

# Optional: ONNX Runtime (uncomment if using ONNX)
# find_package(onnxruntime REQUIRED)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${OpenCV_INCLUDE_DIRS})

# Source files
set(SOURCES
    src/main.cpp
    src/YOLODetector.cpp
    src/SORTTracker.cpp
    src/KalmanFilter.cpp
    src/HungarianAlgorithm.cpp
    src/ROIManager.cpp
    src/VideoProcessor.cpp
    src/ReportGenerator.cpp
    src/UIManager.cpp
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Link libraries
target_link_libraries(${PROJECT_NAME} 
    ${OpenCV_LIBS}
    # onnxruntime  # Uncomment if using ONNX
)

# Compiler warnings
target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall -Wextra -Wpedantic
)

# Installation
install(TARGETS ${PROJECT_NAME} DESTINATION bin)

# Copy assets
install(DIRECTORY assets/ DESTINATION share/${PROJECT_NAME}/assets)