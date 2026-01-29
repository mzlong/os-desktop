# macOS Qt6 开发环境安装指南

本指南将帮助你在 macOS 上安装 Qt6 开发和调试环境。

## 方法一：使用 Homebrew（推荐）

### 1. 安装 Homebrew（如果尚未安装）

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

### 2. 安装 Qt6 和相关工具

```bash
# 更新 Homebrew
brew update

# 安装 Qt6 核心库
brew install qt@6

# 安装 CMake（如果尚未安装）
brew install cmake

# 安装构建工具
brew install make
```

### 3. 配置环境变量

将以下内容添加到你的 shell 配置文件（`~/.zshrc` 或 `~/.bash_profile`）：

```bash
# Qt6 环境变量
export PATH="/opt/homebrew/opt/qt@6/bin:$PATH"
export LDFLAGS="-L/opt/homebrew/opt/qt@6/lib"
export CPPFLAGS="-I/opt/homebrew/opt/qt@6/include"

# 对于 Intel Mac，路径可能是：
# export PATH="/usr/local/opt/qt@6/bin:$PATH"
# export LDFLAGS="-L/usr/local/opt/qt@6/lib"
# export CPPFLAGS="-I/usr/local/opt/qt@6/include"
```

然后重新加载配置：

```bash
source ~/.zshrc  # 或 source ~/.bash_profile
```

### 4. 验证安装

```bash
# 检查 Qt6 版本
qmake6 --version

# 检查 CMake 版本
cmake --version

# 查找 Qt6 安装路径
brew --prefix qt@6
```

## 方法二：使用 Qt 官方安装器

### 1. 下载 Qt 安装器

访问 [Qt 官网](https://www.qt.io/download-open-source) 下载 Qt Online Installer。

### 2. 安装 Qt6

1. 运行安装器
2. 登录或创建 Qt 账户（免费）
3. 选择安装路径（推荐：`~/Qt`）
4. 选择组件：
   - **Qt 6.10.1**（或最新版本）
   - **Qt Creator**（IDE，推荐）
   - **Qt Quick Controls 2**
   - **Qt Design Studio**（可选）

### 3. 配置环境变量

将以下内容添加到 `~/.zshrc` 或 `~/.bash_profile`：

```bash
# Qt6 环境变量（根据实际安装路径调整）
export PATH="$HOME/Qt/6.10.1/macos/bin:$PATH"
export QTDIR="$HOME/Qt/6.10.1/macos"
export CMAKE_PREFIX_PATH="$HOME/Qt/6.10.1/macos"
```

然后重新加载配置：

```bash
source ~/.zshrc
```

## 安装开发工具

### Qt Creator（推荐 IDE）

如果使用 Homebrew：

```bash
brew install --cask qt-creator
```

如果使用 Qt 官方安装器，Qt Creator 会随 Qt6 一起安装。

### 调试工具

```bash
# 安装 GDB（调试器）
brew install gdb

# 或使用 LLDB（macOS 自带，推荐）
# LLDB 已经包含在 Xcode Command Line Tools 中
```

## 验证开发环境

### 1. 检查 Qt6 组件

```bash
# 检查 Qt6 是否可以被 CMake 找到
cmake --find-package -DNAME=Qt6 -DCOMPILER_ID=GNU -DLANGUAGE=CXX -DMODE=EXIST

# 或运行项目的 CMake 配置
cd /Users/leo/Documents/aios/instaon_new/kde
mkdir -p build && cd build
cmake ..
```

### 2. 测试编译

```bash
# 在项目目录中
cd /Users/leo/Documents/aios/instaon_new/kde
mkdir -p build && cd build
cmake ..
make -j$(sysctl -n hw.ncpu)
```

## 常见问题

### 1. CMake 找不到 Qt6

**解决方案：**

```bash
# 设置 CMAKE_PREFIX_PATH
export CMAKE_PREFIX_PATH="/opt/homebrew/opt/qt@6:$CMAKE_PREFIX_PATH"

# 或在 CMakeLists.txt 中添加（临时方案）
# set(CMAKE_PREFIX_PATH "/opt/homebrew/opt/qt@6")
```

### 2. 链接错误

确保所有 Qt6 库都在 PATH 中：

```bash
# 检查 Qt6 库路径
ls -la /opt/homebrew/opt/qt@6/lib/

# 如果使用官方安装器
ls -la ~/Qt/6.10.1/macos/lib/
```

### 3. 权限问题

如果遇到权限问题：

```bash
# 修复 Homebrew 权限
sudo chown -R $(whoami) /opt/homebrew

# 或对于 Intel Mac
sudo chown -R $(whoami) /usr/local
```

## 项目特定配置

### 使用 Homebrew 安装的 Qt6

在项目根目录创建 `setup_macos.sh`：

```bash
#!/bin/bash
# 设置 Qt6 环境变量
export PATH="/opt/homebrew/opt/qt@6/bin:$PATH"
export CMAKE_PREFIX_PATH="/opt/homebrew/opt/qt@6:$CMAKE_PREFIX_PATH"

# 构建项目
mkdir -p build && cd build
cmake ..
make -j$(sysctl -n hw.ncpu)
```

### 使用 Qt 官方安装器的 Qt6

修改 `setup_macos.sh`：

```bash
#!/bin/bash
# 设置 Qt6 环境变量（根据实际路径调整）
export PATH="$HOME/Qt/6.10.1/macos/bin:$PATH"
export CMAKE_PREFIX_PATH="$HOME/Qt/6.10.1/macos:$CMAKE_PREFIX_PATH"

# 构建项目
mkdir -p build && cd build
cmake ..
make -j$(sysctl -n hw.ncpu)
```

## 推荐的开发工作流

### 1. 使用 Qt Creator

1. 打开 Qt Creator
2. 选择 `File` -> `Open File or Project`
3. 选择项目的 `CMakeLists.txt`
4. 配置构建目录（例如：`build`）
5. 点击 `Configure Project`
6. 点击 `Build` -> `Build All`

### 2. 使用命令行

```bash
# 设置环境（如果使用 Homebrew）
export PATH="/opt/homebrew/opt/qt@6/bin:$PATH"
export CMAKE_PREFIX_PATH="/opt/homebrew/opt/qt@6:$CMAKE_PREFIX_PATH"

# 构建
cd /Users/leo/Documents/aios/instaon_new/kde
mkdir -p build && cd build
cmake ..
make -j$(sysctl -n hw.ncpu)

# 运行
./kde-custom-app
```

### 3. 调试

使用 Qt Creator：
- 设置断点
- 按 F5 开始调试
- 使用调试工具栏控制执行

使用命令行（LLDB）：
```bash
lldb ./kde-custom-app
(lldb) breakpoint set --name main
(lldb) run
```

## 依赖检查清单

- [ ] Qt6 Core 已安装
- [ ] Qt6 Quick 已安装
- [ ] Qt6 QuickControls2 已安装
- [ ] CMake 3.16+ 已安装
- [ ] C++17 编译器（clang/gcc）已安装
- [ ] 环境变量已配置
- [ ] CMake 可以找到 Qt6

## 下一步

安装完成后，你可以：

1. 运行 `./build.sh` 构建项目
2. 在 Qt Creator 中打开项目进行开发
3. 查看 `INSTALL.md` 了解项目安装说明

## 参考资源

- [Qt6 官方文档](https://doc.qt.io/qt-6/)
- [Qt Creator 用户指南](https://doc.qt.io/qtcreator/)
- [CMake Qt6 文档](https://cmake.org/cmake/help/latest/manual/cmake-qt.7.html)
