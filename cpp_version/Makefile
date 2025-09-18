# Vehicle Detection and Counter - C++ Version

CC=g++
CXXFLAGS=-std=c++17 -O3 -Wall -Wextra -Wpedantic -march=native
INCLUDES=-Iinclude
OPENCV_FLAGS=`pkg-config --cflags --libs opencv4`

# Source files
SRCDIR=src
SOURCES=$(wildcard $(SRCDIR)/*.cpp)
OBJECTS=$(SOURCES:.cpp=.o)
TARGET=VehicleDetectionCounter

# Default target
all: $(TARGET)

# Build target
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(OPENCV_FLAGS)

# Build object files
%.o: %.cpp
	$(CC) $(CXXFLAGS) $(INCLUDES) -c $< -o $@ $(OPENCV_FLAGS)

# Clean build files
clean:
	rm -f $(OBJECTS) $(TARGET)

# Install target
install: $(TARGET)
	cp $(TARGET) /usr/local/bin/
	mkdir -p /usr/local/share/VehicleDetectionCounter/
	cp -r assets/* /usr/local/share/VehicleDetectionCounter/

# Uninstall
uninstall:
	rm -f /usr/local/bin/$(TARGET)
	rm -rf /usr/local/share/VehicleDetectionCounter/

.PHONY: all clean install uninstall