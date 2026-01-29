#!/bin/bash

# macOS Qt6 开发环境设置脚本
# 使用方法: source setup_macos.sh 或 . setup_macos.sh

echo "=== macOS Qt6 开发环境设置 ==="

# 检测 Qt6 安装位置
QT6_HOMEBREW_PATH="/opt/homebrew/opt/qt@6"
QT6_INTEL_PATH="/usr/local/opt/qt@6"
QT6_OFFICIAL_PATH="$HOME/Qt/6.10.1/macos"

QT6_PATH=""

# 检查 Homebrew 安装（Apple Silicon）
if [ -d "$QT6_HOMEBREW_PATH" ]; then
    QT6_PATH="$QT6_HOMEBREW_PATH"
    echo "✓ 找到 Qt6 (Homebrew - Apple Silicon): $QT6_PATH"
# 检查 Homebrew 安装（Intel）
elif [ -d "$QT6_INTEL_PATH" ]; then
    QT6_PATH="$QT6_INTEL_PATH"
    echo "✓ 找到 Qt6 (Homebrew - Intel): $QT6_PATH"
# 检查官方安装器安装
elif [ -d "$QT6_OFFICIAL_PATH" ]; then
    QT6_PATH="$QT6_OFFICIAL_PATH"
    echo "✓ 找到 Qt6 (官方安装器): $QT6_PATH"
else
    echo "✗ 未找到 Qt6 安装"
    echo ""
    echo "请先安装 Qt6："
    echo "  方法1: brew install qt@6"
    echo "  方法2: 从 https://www.qt.io/download 下载安装器"
    echo ""
    exit 1
fi

# 设置环境变量
export PATH="$QT6_PATH/bin:$PATH"
export CMAKE_PREFIX_PATH="$QT6_PATH:$CMAKE_PREFIX_PATH"
export LDFLAGS="-L$QT6_PATH/lib"
export CPPFLAGS="-I$QT6_PATH/include"

echo "✓ 已设置 Qt6 环境变量"
echo ""

# 验证安装
echo "=== 验证安装 ==="
if command -v qmake6 &> /dev/null; then
    echo "✓ qmake6: $(qmake6 --version | head -n 1)"
else
    echo "✗ qmake6 未找到，尝试 qmake..."
    if command -v qmake &> /dev/null; then
        QMAKE_VERSION=$(qmake --version | head -n 1)
        echo "✓ qmake: $QMAKE_VERSION"
        # 检查是否是 Qt6
        if echo "$QMAKE_VERSION" | grep -q "Qt version 6"; then
            echo "✓ 确认是 Qt6"
        else
            echo "⚠ 警告: 检测到的可能是 Qt5，请确保安装的是 Qt6"
        fi
    else
        echo "✗ qmake 也未找到"
    fi
fi

if command -v cmake &> /dev/null; then
    echo "✓ cmake: $(cmake --version | head -n 1)"
else
    echo "✗ cmake 未找到，请安装: brew install cmake"
fi

echo ""
echo "=== 环境已设置完成 ==="
echo ""
echo "现在可以运行以下命令构建项目："
echo "  mkdir -p build && cd build"
echo "  cmake .."
echo "  make -j\$(sysctl -n hw.ncpu)"
echo ""
echo "或者直接运行: ./build.sh"
echo ""
