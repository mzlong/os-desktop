#!/bin/bash

cd /Users/leo/Documents/aios/os-desktop/
rm -rf build

mkdir -p build && cd build
cmake ..
make -j$(sysctl -n hw.ncpu)
./os-desktop