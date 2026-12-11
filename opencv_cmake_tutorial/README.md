# OpenCV + CMake + VSCode 环境搭建教程（Ubuntu 虚拟机版）

> 记录在 VMware 里的 Ubuntu 22.04.5 上，从零搭出一个「能编译、能补全、能调试、能弹窗」的 OpenCV C++ 工程。
> 环境：Ubuntu 22.04.5 LTS（Xorg 会话）、OpenCV 4.5.4、g++ 11.4.0、CMake 3.22.1、VSCode Remote-SSH

## 0. 为什么需要 CMake

直接 `g++ main.cpp -o main` 也能跑，但只要代码里出现 `#include <opencv2/opencv.hpp>`，就必须告诉编译器两件事：

| 阶段 | 缺什么 | 报错长什么样 |
|---|---|---|
| 编译 | 头文件在哪（`-I`） | `fatal error: opencv2/opencv.hpp: 没有那个文件或目录` |
| 链接 | 库在哪、链接哪些（`-l`） | `undefined reference to cv::imread(...)` |

手写这两串参数很痛苦：

```bash
g++ main.cpp -o main \
  -I/usr/include/opencv4 \
  -lopencv_core -lopencv_imgproc -lopencv_highgui -lopencv_imgcodecs
```

CMake 的作用就是把这堆参数交给 `find_package(OpenCV)` 自动查出来，不用记。

## 1. 安装依赖

Ubuntu 22.04 仓库里的 `libopencv-dev` 是 4.5.4，正好和 ROS 2 Humble 的 `cv_bridge` 版本一致，不会打架。

```bash
sudo apt update
sudo apt install -y build-essential cmake gdb libopencv-dev
```

验证：

```bash
pkg-config --modversion opencv4     # 4.5.4
python3 -c "import cv2; print(cv2.__version__)"   # 4.5.4
```

> 装了 ROS 2 Humble 的系统一般已经自带 `libopencv-dev`，可以先 `dpkg -l | grep libopencv` 确认，避免重复安装。

## 2. 工程结构

```
projects/
├── CMakeLists.txt
├── Resources/
│   └── test.png          # 程序读的图片
├── program1.cpp
├── program2.cpp
├── build/                # 编译产物，不提交
└── .vscode/
    ├── settings.json
    ├── c_cpp_properties.json
    ├── tasks.json
    └── launch.json
```

## 3. CMakeLists.txt 逐行讲解

```cmake
cmake_minimum_required(VERSION 3.16)
project(projects LANGUAGES CXX)
```

- 声明 CMake 最低版本 3.16（Ubuntu 22.04 自带 3.22.1，够用）
- 工程名 `projects`，`LANGUAGES CXX` 只启用 C++ 编译器，配置更快

```cmake
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
```

- `17`：用 C++17
- `REQUIRED ON`：不允许编译器退回旧标准，否则遇到不支持的写法会静默降级，很难查
- `EXPORT_COMPILE_COMMANDS`：生成 `build/compile_commands.json`，VSCode 的 IntelliSense 靠它精确解析头文件，比手写 includePath 靠谱

```cmake
find_package(OpenCV REQUIRED)
message(STATUS "OpenCV ${OpenCV_VERSION}")
```

**整份文件里最关键的一句。** 它会去找系统的 `OpenCVConfig.cmake`（本机在 `/usr/lib/x86_64-linux-gnu/cmake/opencv4/`），导入三个变量：

| 变量 | 本机实际值 | 用途 |
|---|---|---|
| `OpenCV_VERSION` | `4.5.4` | 版本判断 |
| `OpenCV_INCLUDE_DIRS` | `/usr/include/opencv4` | 编译期找头文件 |
| `OpenCV_LIBS` | `opencv_core; opencv_imgproc; opencv_highgui; ...` | 链接期找 `libopencv_*.so` |

`REQUIRED` 的意思是找不到就立刻中止配置并报错，而不是拖到编译时才报「找不到头文件」。

```cmake
file(GLOB APP_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
foreach(src ${APP_SOURCES})
    get_filename_component(app_name ${src} NAME_WE)
    add_executable(${app_name} ${src})
    target_include_directories(${app_name} PRIVATE ${OpenCV_INCLUDE_DIRS})
    target_link_libraries(${app_name} PRIVATE ${OpenCV_LIBS})
    message(STATUS "  executable: ${app_name}")
endforeach()
```

- `GLOB`：把根目录所有 `.cpp` 收集成列表
- `NAME_WE`：取不带扩展名的文件名，`program2.cpp` → 可执行文件 `program2`
- `add_executable`：定义编译目标
- `target_include_directories(... PRIVATE ...)`：给编译命令加 `-I/usr/include/opencv4`，**解决「无法打开源文件 opencv2/xxx.hpp」**
- `target_link_libraries(... PRIVATE ...)`：给链接命令加 `-lopencv_core -lopencv_imgproc ...`，**解决「undefined reference」**

`PRIVATE` 表示这些依赖只给自己用，不传递给依赖本目标的其它目标（本例没有，所以写 PRIVATE 最合适）。

> 注意：`GLOB` 在**配置阶段**求值，新增 `.cpp` 后必须重新跑一次 `cmake -S . -B build`，否则新文件不会被编进去。

## 4. VSCode 配置四件套

远端需要两个扩展（在虚拟机里装，装一次永久生效）：

- `ms-vscode.cpptools`：C/C++ 语言支持
- `ms-vscode.cmake-tools`：底部生成/调试按钮，最接近 Visual Studio 的体验

### 4.1 settings.json

```json
{
  "cmake.sourceDirectory": "${workspaceFolder}",
  "cmake.buildDirectory": "${workspaceFolder}/build",
  "cmake.configureOnOpen": true,
  "C_Cpp.default.includePath": [
    "${workspaceFolder}/**",
    "/usr/include/opencv4",
    "/usr/include/opencv4/opencv2"
  ],
  "C_Cpp.default.cppStandard": "c++17",
  "C_Cpp.default.compilerPath": "/usr/bin/g++",
  "C_Cpp.default.intelliSenseMode": "linux-gcc-x64"
}
```

### 4.2 c_cpp_properties.json

```json
{
  "configurations": [
    {
      "name": "Linux",
      "includePath": [
        "${workspaceFolder}/**",
        "/usr/include/opencv4",
        "/usr/include/opencv4/opencv2"
      ],
      "compilerPath": "/usr/bin/g++",
      "cStandard": "gnu17",
      "cppStandard": "gnu++17",
      "intelliSenseMode": "linux-gcc-x64"
    }
  ],
  "version": 4
}
```

没有这个文件，头文件会全程标红波浪线，但编译其实是成功的——那是 IntelliSense 的问题，不是代码的问题。

### 4.3 tasks.json

三个任务：配置、编译、运行。运行任务必须带 `DISPLAY`，见第 6 节。

```json
{
  "version": "2.0.0",
  "tasks": [
    {
      "label": "生成：cmake 配置",
      "type": "shell",
      "command": "cmake",
      "args": ["-S", ".", "-B", "build", "-DCMAKE_BUILD_TYPE=Debug"],
      "options": { "cwd": "${workspaceFolder}" },
      "problemMatcher": []
    },
    {
      "label": "生成：编译全部",
      "type": "shell",
      "command": "cmake",
      "args": ["--build", "build", "-j4"],
      "options": { "cwd": "${workspaceFolder}" },
      "dependsOn": "生成：cmake 配置",
      "group": { "kind": "build", "isDefault": true },
      "problemMatcher": ["$gcc"]
    },
    {
      "label": "运行当前文件",
      "type": "shell",
      "command": "${workspaceFolder}/build/${fileBasenameNoExtension}",
      "options": {
        "cwd": "${workspaceFolder}",
        "env": {
          "DISPLAY": ":0",
          "XAUTHORITY": "/run/user/1000/gdm/Xauthority"
        }
      },
      "dependsOn": "生成：编译全部",
      "problemMatcher": []
    }
  ]
}
```

### 4.4 launch.json

```json
{
  "version": "0.2.0",
  "configurations": [
    {
      "name": "调试当前文件（F5）",
      "type": "cppdbg",
      "request": "launch",
      "program": "${workspaceFolder}/build/${fileBasenameNoExtension}",
      "args": [],
      "stopAtEntry": false,
      "cwd": "${workspaceFolder}",
      "environment": [
        { "name": "DISPLAY", "value": ":0" },
        { "name": "XAUTHORITY", "value": "/run/user/1000/gdm/Xauthority" }
      ],
      "externalConsole": false,
      "MIMode": "gdb",
      "miDebuggerPath": "/usr/bin/gdb",
      "preLaunchTask": "生成：编译全部",
      "setupCommands": [
        { "text": "-enable-pretty-printing", "ignoreFailures": true }
      ]
    }
  ]
}
```

## 5. 图片资源放哪

OpenCV 跑在 Linux 里，`imread("xxx.png")` 找的是**虚拟机内的路径**，Windows 上的文件它看不见。三种方式：

1. **VSCode 拖拽上传**：直接把图片拖进左侧资源管理器，最快
2. **VMware 共享文件夹**：虚拟机设置 → 选项 → 共享文件夹 → 添加 Windows 目录，虚拟机里读 `/mnt/hgfs/xxx/`
3. **scp**：`scp 本地路径 zzx@192.168.95.128:~/images/`

**相对路径的坑**：相对路径是按「程序运行时的工作目录」算的。配置里 `cwd` 是工程根目录，所以 `Resources/test.png` 能找到；如果手动 `cd build` 再跑，就得用 `../Resources/test.png`。最稳的是绝对路径。

## 6. 高频报错排查表

| 报错 | 原因 | 解决 |
|---|---|---|
| `'::main' must return 'int'` | 写了 `void main()` | 改成 `int main()`，末尾 `return 0;` |
| `opencv2/geometry/2d.hpp: 没有那个文件或目录` | 该头文件**在 OpenCV 里不存在**（AI 生成的幻觉头文件） | 删掉；`cv::Point`/`cv::Rect` 由 `core/types.hpp` 提供，`imgproc.hpp` 已间接包含 |
| 编译期 `无法打开源文件 opencv2/xxx.hpp`（红色波浪线但能编过） | IntelliSense 缺 includePath | 补 `c_cpp_properties.json`，或让 `compile_commands.json` 生效 |
| 链接期 `undefined reference to cv::xxx` | 没 `target_link_libraries` | 补 `${OpenCV_LIBS}` |
| 只输出一行尺寸就退出，没有窗口 | `Can't initialize GTK backend` —— 缺 `DISPLAY` | 任务/调试配置里加 `DISPLAY=:0`、`XAUTHORITY=/run/user/1000/gdm/Xauthority` |
| 输出 `[0 x 0]`，窗口不出来 | `imread` 失败返回空 Mat（路径错） | 加 `if (img.empty()) { /* 打印路径 */ return -1; }` |
| 程序不退出 | `waitKey(0)` 在等按键 | 点一下窗口按任意键；或改 `waitKey(1)` |

### 关于 GTK backend 的补充

VSCode 的「任务」和「调试」是用 `bash -c '命令'` 启动的**非交互 shell**，**不读 `~/.bashrc`**。所以在 `~/.bashrc` 里写 `export DISPLAY=:0` 只对「手动敲命令的终端」生效，对 F5 / Ctrl+Shift+B 完全无效——必须在 `tasks.json` 的 `env` 和 `launch.json` 的 `environment` 里显式传。

会话类型也要确认：Wayland 下 VMware 剪贴板和部分 GUI 行为都不正常，切 Xorg：

```bash
grep -q "^WaylandEnable=false" /etc/gdm3/custom.conf || \
  echo "WaylandEnable=false" | sudo tee -a /etc/gdm3/custom.conf
sudo systemctl restart gdm3
```

## 7. 快捷键（对照 Visual Studio）

| Visual Studio | VSCode |
|---|---|
| 生成解决方案 | `Ctrl + Shift + B` |
| 启动调试 | `F5` |
| 开始执行(不调试) | `Ctrl + F5` |
| 断点 | `F9` |
| 逐过程 / 逐语句 | `F10` / `F11` |
| 停止调试 | `Shift + F5` |

## 8. 验证清单

```bash
cd ~/projects
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j4
./build/program2          # 应弹出三个窗口并打印图片尺寸
```

配置成功的标志：

- 配置阶段打印 `-- Found OpenCV: /usr (found version "4.5.4")`
- 编译阶段 `[100%] Built target`
- 运行时三个 `imshow` 窗口正常出现，`waitKey(0)` 能等到按键

---

配套文件：本目录下 `CMakeLists.txt`、`.vscode/`、`src/main.cpp` 可直接复制到自己的工程使用。