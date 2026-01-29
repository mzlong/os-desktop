#!/bin/bash

# Installation script for os-desktop

set -e

echo "Deploy os-desktop..."

cd /home/yu/os-desktop/

sh build.sh 

sh install.sh

sudo systemctl restart sddm