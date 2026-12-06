# ============================================================
#  作业第 5 题 CMakeLists.txt
#  作用：把 src/main.cpp 编译成可执行文件，并链接 OpenCV
# ============================================================

# 最低 CMake 版本要求
cmake_minimum_required(VERSION 3.10)

# 工程名称，语言为 C++
project(Homework5 LANGUAGES CXX)

# 使用 C++17 标准，并强制要求（不支持就报错，不偷偷降级）
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 强制编译器按 UTF-8 读源码，避免中文注释乱码
add_compile_options("/utf-8")

# --- 手动指定 OpenCV 的位置（因为 OpenCV 是手动解压安装的，未注册到系统） ---
set(OpenCV_INCLUDE_DIRS "D:/opencv/opencv/build/include")
set(OpenCV_LIBRARIES "D:/opencv/opencv/build/x64/vc16/lib/opencv_world480.lib")
set(OpenCV_DLL "D:/opencv/opencv/build/x64/vc16/bin/opencv_world480.dll")

# 告诉编译器：头文件去这里找
include_directories(${OpenCV_INCLUDE_DIRS})

# 把 main.cpp 编译成可执行文件 main
add_executable(main src/main.cpp)

# 链接 OpenCV 库（不链接会报"无法解析的外部符号"）
target_link_libraries(main ${OpenCV_LIBRARIES})

# 编译后自动把 opencv 的 dll 复制到 exe 旁边，保证运行时能找到
add_custom_command(TARGET main POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${OpenCV_DLL} $<TARGET_FILE_DIR:main>)
