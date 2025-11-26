#!/bin/bash

# Colors for output
GREEN='\033[0;32m'
BLUE='\033[0;34m'
RED='\033[0;31m'
NC='\033[0m' # No Color

echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}Building Threading & Smart Pointers${NC}"
echo -e "${BLUE}========================================${NC}\n"

# Clean previous build
echo -e "${GREEN}[1/4] Cleaning previous build...${NC}"
rm -rf build/*
rm -f threading_app app.log output_safe.txt output_unsafe.txt

# Create build directory if it doesn't exist
mkdir -p build

# Configure with CMake
echo -e "${GREEN}[2/4] Configuring with CMake...${NC}"
cd build
cmake .. || {
    echo -e "${RED}CMake configuration failed!${NC}"
    exit 1
}

# Build
echo -e "${GREEN}[3/4] Compiling...${NC}"
cmake --build . || {
    echo -e "${RED}Compilation failed!${NC}"
    exit 1
}

cd ..

# Check if executable was created
if [ ! -f "./threading_app" ]; then
    echo -e "${RED}Error: Executable not found!${NC}"
    exit 1
fi

echo -e "${GREEN}[4/4] Build successful!${NC}\n"

# Run the application
echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}Running Application${NC}"
echo -e "${BLUE}========================================${NC}\n"

./threading_app

# Show generated files
echo -e "\n${BLUE}========================================${NC}"
echo -e "${BLUE}Generated Files${NC}"
echo -e "${BLUE}========================================${NC}\n"

if [ -f "app.log" ]; then
    echo -e "${GREEN}app.log${NC} (Logger output)"
    echo ""
fi

if [ -f "output_unsafe.txt" ]; then
    echo -e "${GREEN}output_unsafe.txt${NC} (WITHOUT mutex)"
    echo ""
fi

if [ -f "output_safe.txt" ]; then
    echo -e "${GREEN}output_safe.txt${NC} (WITH mutex)"
    echo ""
fi

echo -e "${GREEN}Build and execution completed successfully!${NC}"