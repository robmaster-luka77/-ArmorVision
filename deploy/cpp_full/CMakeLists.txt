# ============================================================
# CMakeLists.txt —— 编译配置
#
# 编译 ArmorVision（YOLO + PnP + 卡尔曼 完整链路）
# 说明：OpenCV 用官方 Windows 预编译包，直接手动指定路径，
#       避开 OpenCVConfig.cmake 和 VS 工具链的兼容问题。
# ============================================================
cmake_minimum_required(VERSION 3.16)
project(ArmorVision LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 强制 UTF-8 编码：解决中文注释在 MSVC 下乱码导致的语法错误
add_compile_options("/utf-8")

# ---- OpenCV 路径（官方预编译包，改这里指向你的 OpenCV）----
set(OpenCV_ROOT "D:/opencv/opencv/build")

# 头文件目录
set(OpenCV_INCLUDE_DIR "${OpenCV_ROOT}/include")

# 库文件（opencv_world480.lib 同时包含所有模块）
set(OpenCV_LIB "${OpenCV_ROOT}/x64/vc16/lib/opencv_world480.lib")

# ---- 源文件 ----
add_executable(armor_vision
    main.cpp
    armor_detector.cpp
    pnp_solver.cpp
    kalman_filter.cpp
)

# ---- 头文件 ----
target_include_directories(armor_vision PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${OpenCV_INCLUDE_DIR}
)

# ---- 链接 OpenCV ----
target_link_libraries(armor_vision PRIVATE ${OpenCV_LIB})

# ---- 拷贝 opencv dll 到输出目录（运行时需要）----
add_custom_command(TARGET armor_vision POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${OpenCV_ROOT}/x64/vc16/bin/opencv_world480.dll"
        $<TARGET_FILE_DIR:armor_vision>
)
