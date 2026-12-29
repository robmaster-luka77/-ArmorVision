# ============================================================
# CMakeLists.txt —— 相机标定程序编译配置
#
# 跨平台：Windows 和 Ubuntu 通用。
#
# 【Ubuntu / Linux】用 find_package 自动查找：
#   sudo apt install libopencv-dev   # 若没装
#   mkdir build && cd build
#   cmake ..
#   make -j4
#   ./calibrate
#
# 【Windows】OpenCV 官方预编译包用 find_package 可能报
#   "no binaries compatible"，所以手动指定路径：
#   mkdir build && cd build
#   cmake -G "Visual Studio 17 2022" -A x64 ..
#   cmake --build . --config Release
#   把棋盘格照片放进 images/，运行 exe
# ============================================================
cmake_minimum_required(VERSION 3.16)
project(calibrate LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 中文注释编码（仅 MSVC 需要，Linux 下无害）
if(MSVC)
    add_compile_options("/utf-8")
endif()

# ---------- OpenCV 查找 ----------
# Windows：手动指定官方预编译包路径（默认 D:/opencv/opencv/build）
# Ubuntu：走 find_package 自动查找
if(WIN32)
    # 改这里指向你的 OpenCV 安装目录
    set(OpenCV_ROOT "D:/opencv/opencv/build" CACHE PATH "OpenCV root")
    set(OpenCV_INCLUDE_DIR "${OpenCV_ROOT}/include")
    set(OpenCV_LIB "${OpenCV_ROOT}/x64/vc16/lib/opencv_world480.lib")
    set(OpenCV_DLL "${OpenCV_ROOT}/x64/vc16/bin/opencv_world480.dll")

    add_executable(calibrate calibrate.cpp)
    target_include_directories(calibrate PRIVATE ${OpenCV_INCLUDE_DIR})
    target_link_libraries(calibrate PRIVATE ${OpenCV_LIB})
    add_custom_command(TARGET calibrate POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${OpenCV_DLL}" $<TARGET_FILE_DIR:calibrate>)
else()
    find_package(OpenCV REQUIRED)
    add_executable(calibrate calibrate.cpp)
    target_link_libraries(calibrate ${OpenCV_LIBS})
endif()
