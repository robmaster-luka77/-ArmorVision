# PnP 测距 C++ 工程化 —— Linux 编译运行指南

> 用途：在 Ubuntu 上把 ArmorVision 的 PnP 测距模块（C++ + CMake）编译并跑通。
> 前提：已经装好 OpenCV（C++ 版）。

---

## 一、这个工程做了什么

一个「假设场景」的 PnP 测距验证程序，**不需要真实摄像头**：

1. 假设一块装甲板（125mm × 55mm）放在相机正前方 Z = 1500mm 处
2. 用投影公式把它的 4 个 3D 角点"拍"到图上（得到 2D 像素坐标）
3. 用 `cv::solvePnP` 从 2D 角点反推距离
4. 对比「反推值」和「真实值」，看误差

**核心验证点**：距离减半（1500→3000），图上像素宽度应翻倍（相似三角形）。

---

## 二、工程文件结构

```
ArmorVision/
├── CMakeLists.txt          # CMake 构建配置
├── include/
│   └── pnp_solver.h        # 头文件（内参结构体、函数声明）
├── src/
│   ├── pnp_solver.cpp      # 实现（角点、投影、solvePnP）
│   └── main.cpp            # 主程序（可调参数 + 命令行传参）
```

---

## 三、Linux 上编译运行步骤（逐条执行）

### 第 1 步：进入项目目录

```bash
cd /path/to/ArmorVision
```

### 第 2 步：创建 build 目录并进入

```bash
mkdir -p build && cd build
```

### 第 3 步：用 CMake 生成构建文件

```bash
cmake ..
```

> 如果报错找不到 OpenCV，先确认已装：`pkg-config --modversion opencv4`

### 第 4 步：编译

```bash
make -j$(nproc)
```

### 第 5 步：运行（默认距离 1500mm）

```bash
./pnp_demo
```

### 第 6 步：改参数验证（距离改成 3000mm）

```bash
./pnp_demo 3000
```

还可以带三个参数：`./pnp_demo <距离Z> <水平X> <垂直Y>`，例如：

```bash
./pnp_demo 3000 100 -20
```

---

## 四、预期输出（验收标准）

### 默认（1500mm）时，关键输出应该是：

```
【答案】板子真实放在：Z=1500.00mm, X=100.00mm, Y=-20.00mm
  -> 图上像素宽度 ≈ 50.00 px（相似三角形：f*W/Z = 50.00 px）

【验收】反推 vs 真实
  距离 Z : 真实 1500.00 mm  vs  反推 1500.00 mm   误差 0.00 mm
  水平 X : 真实  100.00 mm  vs  反推  100.00 mm   误差 0.00 mm
  垂直 Y : 真实  -20.00 mm  vs  反推  -20.00 mm   误差 0.00 mm
```

### 改成 3000mm（./pnp_demo 3000）时，应看到：

```
  -> 图上像素宽度 ≈ 25.00 px（相似三角形：f*W/Z = 25.00 px）
  距离 Z : 真实 3000.00 mm  vs  反推 3000.00 mm   误差 0.00 mm
```

**要点**：距离 1500→3000，像素宽度 50→25（减半），反推误差仍为 0。

---

## 五、如何在代码里改参数（不用命令行）

打开 `src/main.cpp`，找到这一段：

```cpp
double TRUE_Z  = 1500.0;   // 真实距离（毫米）
double TRUE_TX = 100.0;    // 真实水平偏移
double TRUE_TY = -20.0;    // 真实垂直偏移
```

改数字，保存，重新 `make`，再 `./pnp_demo`。

---

## 六、给其他 AI 的第一句话（直接复制）

> 请帮我在 Ubuntu 上编译并运行一个 C++ + CMake 的 PnP 测距项目。项目在 /path/to/ArmorVision，结构是 include/pnp_solver.h、src/pnp_solver.cpp、src/main.cpp、CMakeLists.txt。请执行：mkdir build && cd build && cmake .. && make，然后运行 ./pnp_demo 和 ./pnp_demo 3000，把两次输出都告诉我。遇到报错先报告，不要跳过。
