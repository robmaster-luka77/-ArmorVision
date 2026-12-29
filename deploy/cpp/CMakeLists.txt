# CMakeLists.txt —— C++ 工程的编译配置
# 作用：告诉 CMake "这个项目叫什么、要编译哪些源文件、依赖什么库"
# 等 OpenCV 环境装好后，用它一键编译，不用手动敲 g++ 命令

cmake_minimum_required(VERSION 3.16)   # CMake 最低版本
project(pnp_solver)                    # 项目名

set(CMAKE_CXX_STANDARD 17)             # 用 C++17 标准

# 查找 OpenCV 库（这是编译能通过的关键）
find_package(OpenCV REQUIRED)

# 生成可执行程序 pnp_solver，源文件是 pnp_solver.cpp
add_executable(pnp_solver pnp_solver.cpp)

# 链接 OpenCV 库
target_link_libraries(pnp_solver ${OpenCV_LIBS})
