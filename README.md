# KDE Custom App

一个自定义的 KDE Plasma 应用程序，支持开机自动全屏启动，包含登录页面和主页功能。

## 功能特性

- ✅ 全屏模式运行
- ✅ 开机自动启动
- ✅ 登录页面和主页
- ✅ 现代化的 Material Design UI
- ✅ 基于 Qt6/QML 开发
- ✅ 顶部边框栏（TopBar）
- ✅ WiFi 功能集成（扫描、连接、断开）
- ✅ 系统电源管理（关机、重启、登出）
- ✅ KDE 面板自动隐藏功能

## 系统要求

- KDE Plasma 桌面环境
- Qt6 (Core, Quick)
- CMake 3.16 或更高版本
- C++17 兼容的编译器

## 构建项目

### 安装依赖

#### Ubuntu/Debian
```bash
sudo apt-get update
sudo apt-get install qt6-base-dev qt6-declarative-dev cmake build-essential
```

#### Fedora
```bash
sudo dnf install qt6-qtbase-devel qt6-qtdeclarative-devel cmake gcc-c++
```

#### Arch Linux
```bash
sudo pacman -S qt6-base qt6-declarative cmake base-devel
```

### 编译

```bash
# 使用构建脚本
chmod +x build.sh
./build.sh

# 或手动构建
mkdir build && cd build
cmake ..
make -j$(nproc)
```

## 安装

### 系统级安装（推荐）

```bash
chmod +x install.sh
sudo ./install.sh
```

这将：
- 安装应用程序到 `/usr/local/bin`
- 安装 QML 文件到 `/usr/local/share/kde-custom-app/qml`
- 安装桌面文件到 `/usr/share/applications`
- 配置自动启动到 `~/.config/autostart`

### 手动安装

```bash
cd build
sudo cmake --install . --prefix /usr/local

# 配置自动启动
mkdir -p ~/.config/autostart
cp ../kde-custom-app-autostart.desktop ~/.config/autostart/kde-custom-app.desktop
```

## 运行

安装后，应用程序可以通过以下方式运行：

1. **手动启动**：在终端运行 `kde-custom-app`
2. **自动启动**：登录 KDE Plasma 后自动启动（如果已配置自动启动）

## 打包

创建分发包：

```bash
chmod +x package.sh
./package.sh
```

这将创建一个 `kde-custom-app-1.0.0.tar.gz` 文件。

## 项目结构

```
kde/
├── CMakeLists.txt          # CMake 构建配置
├── qml.qrc                 # QML 资源文件
├── src/                    # C++ 源代码
│   ├── main.cpp           # 主程序入口
│   ├── AppManager.h       # 应用管理器头文件
│   ├── AppManager.cpp     # 应用管理器实现
│   ├── SystemManager.h    # 系统管理器头文件（WiFi、电源管理）
│   └── SystemManager.cpp  # 系统管理器实现
├── qml/                    # QML 界面文件
│   ├── main.qml           # 主窗口
│   ├── LoginPage.qml      # 登录页面
│   ├── HomePage.qml       # 主页
│   └── TopBar.qml         # 顶部边框栏组件
├── scripts/                # 脚本文件
│   ├── build.sh           # 构建脚本
│   ├── install.sh         # 安装脚本
│   ├── package.sh         # 打包脚本
│   ├── hide-kde-panels.sh      # 隐藏KDE面板脚本
│   ├── restore-kde-panels.sh   # 恢复KDE面板脚本
│   └── setup-kde-desktop.sh    # 完整设置脚本
├── kde-custom-app.desktop          # 桌面文件
└── kde-custom-app-autostart.desktop # 自动启动配置
```

## 隐藏 KDE 默认菜单和面板

应用程序启动后，KDE Plasma 的默认面板和菜单栏仍然可见。要隐藏它们：

### 方法 1: 使用设置脚本（推荐）

```bash
chmod +x scripts/setup-kde-desktop.sh
./scripts/setup-kde-desktop.sh
```

### 方法 2: 手动隐藏面板

```bash
chmod +x scripts/hide-kde-panels.sh
./scripts/hide-kde-panels.sh
```

### 恢复 KDE 面板

如果需要恢复 KDE 默认面板：

```bash
chmod +x scripts/restore-kde-panels.sh
./scripts/restore-kde-panels.sh
```

## 自定义配置

### 修改自动启动

编辑 `~/.config/autostart/kde-custom-app.desktop` 文件，可以：
- 禁用自动启动：设置 `Hidden=true`
- 修改启动参数：编辑 `Exec` 行

### 修改登录验证

编辑 `src/AppManager.cpp` 中的 `validateCredentials()` 函数来实现自定义的认证逻辑。

### WiFi 功能

WiFi 功能通过 NetworkManager (nmcli) 实现。确保系统已安装并运行 NetworkManager：

```bash
# 检查 NetworkManager 状态
systemctl status NetworkManager

# 如果没有安装，安装它
sudo apt-get install network-manager  # Ubuntu/Debian
sudo dnf install NetworkManager       # Fedora
```

### 电源管理权限

关机、重启功能需要适当的系统权限。如果遇到权限问题：

1. 确保用户有权限执行 `systemctl` 命令
2. 或者使用 `sudo` 运行应用程序（不推荐）
3. 或者配置 polkit 规则允许用户执行电源管理操作

## 故障排除

### 应用程序无法启动

1. 检查 Qt6 是否正确安装：`qmake6 --version`
2. 检查依赖库：`ldd build/kde-custom-app`
3. 查看错误日志：在终端运行应用程序查看输出

### 自动启动不工作

1. 检查桌面文件位置：`~/.config/autostart/kde-custom-app.desktop`
2. 检查文件权限：`chmod 644 ~/.config/autostart/kde-custom-app.desktop`
3. 验证 Exec 路径：确保路径正确且可执行

### 全屏模式问题

如果全屏模式不工作，检查：
- 窗口管理器设置
- 应用程序权限
- KDE Plasma 版本兼容性

## 开发

### 添加新页面

1. 在 `qml/` 目录创建新的 QML 文件
2. 在 `qml.qrc` 中添加资源引用
3. 在 `main.qml` 中添加页面组件和导航逻辑

### 修改 UI 主题

编辑 `qml/main.qml` 中的 Material 主题设置：
- `Material.theme`: 主题（Light/Dark）
- `Material.accent`: 强调色

## 许可证

本项目采用 MIT 许可证。

## 贡献

欢迎提交 Issue 和 Pull Request！

