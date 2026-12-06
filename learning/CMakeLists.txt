# ============================================================
#  ArmorVision - 统一 CMake 构建
#
#  一个工程，管理所有实验程序：
#    vision_review  -> 颜色提取 + 轮廓提取（今天）
#    filter_demo    -> 滤波去噪对比
#    pnp_demo       -> PnP 测距
#
#  在终端里这样编译运行（Windows + MSVC）：
#    1) 打开"x64 Native Tools Command Prompt"或先跑 vcvars64.bat
#    2) cmake -B build
#    3) cmake --build build --config Release
#    4) 运行 build\Release\vision_review.exe
# ============================================================

cmake_minimum_required(VERSION 3.10)
project(ArmorVision LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# MSVC 用 UTF-8，避免中文注释乱码
if(MSVC)
    add_compile_options(/utf-8)
endif()

# ---------- OpenCV 路径（Windows 手动指定） ----------
set(OpenCV_INCLUDE_DIRS "D:/opencv/opencv/build/include")
set(OpenCV_LIBRARIES    "D:/opencv/opencv/build/x64/vc16/lib/opencv_world480.lib")
set(OpenCV_DLL          "D:/opencv/opencv/build/x64/vc16/bin/opencv_world480.dll")

include_directories(${OpenCV_INCLUDE_DIRS})
include_directories(${PROJECT_SOURCE_DIR}/include)

# ---------- 可执行程序 ----------
add_executable(vision_review src/vision_review.cpp)
add_executable(filter_demo   src/filter_demo.cpp)
add_executable(pnp_demo      src/main.cpp src/pnp_solver.cpp)
add_executable(armor_detect  src/armor_detect.cpp)
add_executable(armor_tune    src/armor_tune.cpp)

# ---------- 链接 OpenCV ----------
target_link_libraries(vision_review ${OpenCV_LIBRARIES})
target_link_libraries(filter_demo   ${OpenCV_LIBRARIES})
target_link_libraries(pnp_demo      ${OpenCV_LIBRARIES})
target_link_libraries(armor_detect  ${OpenCV_LIBRARIES})
target_link_libraries(armor_tune    ${OpenCV_LIBRARIES})

# ---------- 编译后自动复制 OpenCV dll 到输出目录（否则运行缺 dll） ----------
foreach(tgt vision_review filter_demo pnp_demo armor_detect armor_tune)
    add_custom_command(TARGET ${tgt} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${OpenCV_DLL} $<TARGET_FILE_DIR:${tgt}>)
endforeach()
