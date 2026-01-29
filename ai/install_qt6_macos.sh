#!/bin/bash

# macOS Qt6 快速安装脚本
# 使用方法: ./install_qt6_macos.sh

set -e

echo "=== Qt6 开发环境安装脚本 ==="
echo ""

# 检查 Homebrew
if ! command -v brew &> /dev/null; then
    echo "✗ Homebrew 未安装"
    echo "请先安装 Homebrew:"
    echo '  /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"'
    exit 1
fi

echo "✓ Homebrew 已安装"
echo ""

# 更新 Homebrew
echo "更新 Homebrew..."
brew update

# 安装 Qt6
echo ""
echo "安装 Qt6..."
brew install qt@6

# 安装 CMake（如果尚未安装）
if ! command -v cmake &> /dev/null; then
    echo ""
    echo "安装 CMake..."
    brew install cmake
else
    echo "✓ CMake 已安装"
fi

# 安装构建工具
if ! command -v make &> /dev/null; then
    echo ""
    echo "安装构建工具..."
    brew install make
else
    echo "✓ Make 已安装"
fi

# 安装 Qt Creator（可选）
echo ""
read -p "是否安装 Qt Creator IDE? (y/n): " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    echo "安装 Qt Creator..."
    brew install --cask qt-creator
    echo "✓ Qt Creator 已安装"
fi


brew install --cask qt6-webengine

echo ""
echo "=== 安装完成 ==="
echo ""

# 检测 Qt6 路径
QT6_PATH="/opt/homebrew/opt/qt@6"
if [ ! -d "$QT6_PATH" ]; then
    QT6_PATH="/usr/local/opt/qt@6"
fi

if [ -d "$QT6_PATH" ]; then
    echo "Qt6 安装路径: $QT6_PATH"
    echo ""
    echo "请将以下内容添加到 ~/.zshrc 文件中："
    echo ""
    echo "# Qt6 环境变量"
    echo "export PATH=\"$QT6_PATH/bin:\$PATH\""
    echo "export CMAKE_PREFIX_PATH=\"$QT6_PATH:\$CMAKE_PREFIX_PATH\""
    echo ""
    echo "然后运行: source ~/.zshrc"
    echo ""
    echo "或者使用项目提供的设置脚本:"
    echo "  source setup_macos.sh"
else
    echo "⚠ 警告: 无法找到 Qt6 安装路径"
fi

echo ""
echo "验证安装："
echo "  qmake6 --version"
echo "  cmake --version"
echo ""
