# Smart RoboMaster

> RoboMaster 视觉自瞄项目 —— 聪明的机甲大师
> 目标：打 RoboMaster 比赛，视觉方向。YOLO + OpenCV + PnP 的完整工程化实战。

## 项目结构

```
SmartRoboMaster/
├── deploy/        ← 部署工程（最终上真机的代码）
│   ├── python/    · YOLO 推理 + 全流程（yolo_test.py 等）
│   ├── cpp/       · C++ 部署（ONNX / OpenCV DNN / PnP）
│   ├── models/    · 训练好的模型权重（best.pt）
│   ├── config/    · 相机标定内参
│   └── docs/      · 实验训练准则、报错与思考记录
│
└── learning/      ← 学习实验场（课程作业 + 概念实验）
    ├── src/       · 颜色提取、轮廓、滤波等实验
    ├── homework3~7 · 课程作业（读图、视频、resize/flip、摄像头、灰度/通道）
    ├── python/    · pnp_solver.py
    ├── include/   · pnp_solver.h
    ├── assets/    · 素材（图片、视频）
    └── docs/      · 学习笔记
```

## 技术栈

- **YOLO**（ultralytics，pose 关键点检测模型，直接输出装甲板 4 角点）
- **OpenCV**（预处理 / HSV / inRange / 形态学 / 轮廓 / 相机标定）
- **PnP 测距**（solvePnP）
- **C++ / CMake**（最终部署）

## 五步实验准则

1. 动手前：先写「我的方案 + 为什么」（练工程判断）
2. 写代码：遇到报错先自己查 5 分钟再问（练排障）
3. 调参：预测 → 验证 → 记录，调出临界点（练调参手感）
4. 做完后：故意改坏几个参数，看会怎样，再修回来（练排障 + 手感）
5. 每个阶段：写一段总结（沉淀经验）

**红线：不要用 AI 一次做完就收工。**
