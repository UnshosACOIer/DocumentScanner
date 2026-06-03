# 本工程使用 CMake 构建一个单体可执行程序。这里声明最低版本，
# 使后续配置在较旧但仍常见的开发环境中也可以工作。
cmake_minimum_required(VERSION 3.10)

# 工程名同时作为默认构建目标名称使用。
project(DocumentScanner)

# 固定使用 C++14。项目依赖 override、成员默认初始化、std::chrono
# 等现代 C++ 能力，显式要求标准可以避免编译器使用过旧的默认模式。
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# OpenCV 提供摄像头采集、图像预处理、轮廓分析、透视变换和窗口显示。
# REQUIRED 表示缺少 OpenCV 时应在配置阶段立即报错，而不是生成不可用目标。
find_package(OpenCV REQUIRED)

# 将 OpenCV 的头文件搜索路径提供给当前目录下的编译目标。
include_directories(include ${OpenCV_INCLUDE_DIRS})

# 可执行程序按职责拆分为六个实现文件：
# - main.cpp：组装对象并驱动实时循环。
# - DocumentScanner.cpp：完成计算机视觉处理。
# - ScanLogger.cpp：记录保存历史并分配下一个文件编号。
# - TerminalUI.cpp：集中管理终端面板和 OpenCV 窗口。
# - CommandHandler.cpp：集中处理按键命令和保存流程。
# - CameraSelector.cpp：探测摄像头并提供交互式设备选择。
# 头文件通过 #include 被编译器自动发现，不必列入目标源文件。
add_executable(DocumentScanner 
    src/main.cpp 
    src/DocumentScanner.cpp 
    src/ScanLogger.cpp
    src/TerminalUI.cpp
    src/CommandHandler.cpp
    src/CameraSelector.cpp
)

# 将 find_package 找到的 OpenCV 组件链接到最终可执行程序。
target_link_libraries(DocumentScanner ${OpenCV_LIBS})
