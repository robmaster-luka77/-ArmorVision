# Homework 6 CMakeLists.txt
cmake_minimum_required(VERSION 3.10)
project(Homework6 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options("/utf-8")

set(OpenCV_INCLUDE_DIRS "D:/opencv/opencv/build/include")
set(OpenCV_LIBRARIES "D:/opencv/opencv/build/x64/vc16/lib/opencv_world480.lib")
set(OpenCV_DLL "D:/opencv/opencv/build/x64/vc16/bin/opencv_world480.dll")

include_directories(${OpenCV_INCLUDE_DIRS})

add_executable(main src/main.cpp)
target_link_libraries(main ${OpenCV_LIBRARIES})

add_custom_command(TARGET main POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${OpenCV_DLL} $<TARGET_FILE_DIR:main>)
