# ============================================================
#  作业第 3 题的 CMakeLists.txt（第 4 题：每一行都要写注释）
# ============================================================

# 声明本工程要求的最低 CMake 版本号（低于 3.10 会报错）
cmake_minimum_required(VERSION 3.10)

# 定义工程名称为 Homework3，并声明这个工程使用 C++ 语言
project(Homework3 LANGUAGES CXX)

# 设置 C++ 标准为 C++17（OpenCV 的新版本需要较新的标准）
set(CMAKE_CXX_STANDARD 17)

# 强制要求使用 C++17，如果编译器不支持就报错（而不是默默降级）
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 如果是 MSVC（Visual Studio 的编译器），加 /utf-8 让编译器按 UTF-8 读源码
# 目的是避免源码里的中文注释在编译时报乱码或警告
if(MSVC)
    add_compile_options(/utf-8)
endif()

# ---- 手动指定 OpenCV 的头文件目录（因为 Windows 上没装 find_package 的配置）----
# 这行把 OpenCV 的 include 目录存进变量 OpenCV_INCLUDE_DIRS
set(OpenCV_INCLUDE_DIRS "D:/opencv/opencv/build/include")

# 这行把 OpenCV 的库文件(.lib)完整路径存进变量 OpenCV_LIBRARIES
# opencv_world480.lib 是把 OpenCV 所有模块打包在一起的"大而全"库
set(OpenCV_LIBRARIES "D:/opencv/opencv/build/x64/vc16/lib/opencv_world480.lib")

# 这行把 OpenCV 的动态库(.dll)完整路径存进变量 OpenCV_DLL
# 运行时需要这个 dll 和 exe 放在一起，否则会提示缺 dll
set(OpenCV_DLL "D:/opencv/opencv/build/x64/vc16/bin/opencv_world480.dll")

# 把 OpenCV 的头文件目录加入全局包含路径，这样 #include <opencv2/...> 才能找到
include_directories(${OpenCV_INCLUDE_DIRS})

# 把本工程的 include 目录也加入包含路径（作业要求保留 include 目录）
include_directories(${PROJECT_SOURCE_DIR}/include)

# ---- 声明要编译的可执行程序 ----
# add_executable(程序名 源文件...) ：把 src/main.cpp 编译成 main 这个可执行文件
add_executable(main src/main.cpp)

# 把 OpenCV 的库链接到 main 这个程序上（不链接就会报"无法解析的外部符号"）
target_link_libraries(main ${OpenCV_LIBRARIES})

# ---- 编译完成后，自动把 OpenCV 的 dll 复制到 exe 所在目录 ----
# 这样运行 exe 时就不会因为找不到 dll 而报错
add_custom_command(TARGET main POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${OpenCV_DLL} $<TARGET_FILE_DIR:main>)
