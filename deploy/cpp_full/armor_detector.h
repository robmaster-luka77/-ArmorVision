// ============================================================
// armor_detector.h —— YOLO 装甲板检测模块（头文件）
//
// 职责：用 OpenCV DNN 加载 best.onnx，检测装甲板，
//       输出「检测框 + 4 个角点 + 类别 + 置信度」。
//
// 关键：best.onnx 是 pose（关键点）模型，输出里直接带了
//       4 个角点（灯条的四个顶点），正好喂给 PnP 测距。
// ============================================================
#pragma once

#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <vector>
#include <string>

namespace armor {

// ---- 一次检测的结果（一个装甲板）----
struct Detection {
    cv::Rect box;                     // 检测框（原图像素坐标）
    std::vector<cv::Point2f> corners; // 4 个角点（原图像素坐标）
    int classId;                      // 类别：0=blue, 1=red
    float confidence;                 // 置信度
    std::string className;            // 类别名 "blue" / "red"
};

// ---- YOLO 装甲板检测器 ----
class ArmorDetector {
public:
    // 构造函数：加载 onnx 模型 + 输入尺寸
    ArmorDetector(const std::string& modelPath,
                  int inputWidth = 640, int inputHeight = 640);

    // 对一帧图像做检测，返回所有检测到的装甲板
    std::vector<Detection> detect(const cv::Mat& frame);

private:
    cv::dnn::Net net_;            // OpenCV DNN 网络
    int inputWidth_;              // 模型输入宽（640）
    int inputHeight_;             // 模型输入高（640）
    float confThreshold_;         // 置信度阈值
    float nmsThreshold_;          // NMS 阈值

    // 预处理：letterbox 等比缩放 + padding，返回缩放比和 padding
    cv::Mat preprocess(const cv::Mat& frame, float& scale, float& padW, float& padH);
};

} // namespace armor
