# ArmorVision

RoboMaster 视觉组装甲板实时检测与测距项目。

结合 **YOLO 目标检测 + PnP 测距**，实现摄像头实时识别装甲板、输出距离，并逐步加入目标跟踪与自瞄。

## 功能

- [x] YOLO 检测装甲板
- [ ] PnP 测距（进行中）
- [ ] 目标跟踪（卡尔曼滤波）
- [ ] C++ / CMake 工程化部署

## 技术栈

- **语言**：Python（快速验证）→ C++（工程化部署）
- **视觉**：OpenCV、YOLO
- **测距**：PnP（solvePnP）+ 相机标定
- **构建**：CMake

## 目录结构

```
ArmorVision/
├── python/          # Python 快速验证脚本
├── src/             # C++ 源码
├── include/         # C++ 头文件
├── config/          # 相机内参等配置
├── models/          # YOLO 模型（.pt / .onnx，不随仓库上传）
├── docs/            # 技术文档
└── assets/          # 演示图片/动图
```

## 快速开始

> 待补充

## 原理

- **检测**：YOLO 在画面中定位装甲板
- **测距**：已知装甲板真实尺寸 + 相机内参，用 PnP 反解距离（相似三角形原理）
- **跟踪**：卡尔曼滤波让检测框稳定锁定移动目标

## License

MIT
