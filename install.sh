#!/bin/bash

# Installation script for os-desktop

set -e

echo "Installing os-desktop..."

# Check if running as root for system-wide installation
if [ "$EUID" -ne 0 ]; then 
    echo "Please run as root (use sudo) for system-wide installation"
    exit 1
fi

BUILD_DIR="build"
if [ ! -d "$BUILD_DIR" ]; then
    echo "Build directory not found. Please run build.sh first."
    exit 1
fi

cd "$BUILD_DIR"

# Install using CMake
echo "Installing application..."
cmake --install . --prefix /usr/local

# Ensure autostart directory exists
AUTOSTART_DIR="$HOME/.config/autostart"
mkdir -p "$AUTOSTART_DIR"

# Copy autostart desktop file
echo "Setting up autostart..."
cp ../os-desktop-autostart.desktop "$AUTOSTART_DIR/os-desktop.desktop"
chmod 644 "$AUTOSTART_DIR/os-desktop.desktop"

echo "Installation completed successfully!"
echo "The application will start automatically on next login."



