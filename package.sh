#!/bin/bash

# Package script for creating distribution package

set -e

echo "Creating distribution package..."

PACKAGE_NAME="os-desktop"
VERSION="1.0.0"
PACKAGE_DIR="${PACKAGE_NAME}-${VERSION}"

# Clean previous package
if [ -d "$PACKAGE_DIR" ]; then
    rm -rf "$PACKAGE_DIR"
fi

# Create package directory structure
mkdir -p "$PACKAGE_DIR"/{src,qml,build,scripts,docs}

# Copy source files
echo "Copying source files..."
cp -r src/* "$PACKAGE_DIR/src/"
cp -r qml/* "$PACKAGE_DIR/qml/"
cp CMakeLists.txt "$PACKAGE_DIR/"
cp qml.qrc "$PACKAGE_DIR/"
cp *.desktop "$PACKAGE_DIR/"

# Copy scripts
cp build.sh "$PACKAGE_DIR/scripts/"
cp install.sh "$PACKAGE_DIR/scripts/"
cp package.sh "$PACKAGE_DIR/scripts/"

# Copy documentation
cp README.md "$PACKAGE_DIR/docs/" 2>/dev/null || true
cp INSTALL.md "$PACKAGE_DIR/docs/" 2>/dev/null || true

# Create tarball
TARBALL="${PACKAGE_NAME}-${VERSION}.tar.gz"
tar -czf "$TARBALL" "$PACKAGE_DIR"

echo "Package created: $TARBALL"
echo "Package size: $(du -h "$TARBALL" | cut -f1)"



