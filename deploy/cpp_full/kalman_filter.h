// ============================================================
// kalman_filter.h —— 卡尔曼滤波模块（头文件）
//
// 职责：把 PnP 测出的「跳动的距离」平滑成「稳定的距离」。
// 这就是你今天吃透的卡尔曼滤波，现在用 OpenCV 的 KalmanFilter 类落地。
//
// 核心概念（复习）：
//   状态 = [位置(距离), 速度]  —— 卡尔曼同时估计距离和速度
//   预测(Predict) → 更新(Update) → 循环
//   增益 K = P/(P+R)，决定"信测量多少"
// ============================================================
#pragma once

#include <opencv2/opencv.hpp>

namespace armor {

// ---- 距离卡尔曼滤波器 ----
// 封装 OpenCV 的 cv::KalmanFilter，专门用来平滑「距离」这一个量。
// 用法：
//   1. DistanceKalman kf;              // 创建
//   2. double smooth = kf.update(z);   // 每帧喂一个 PnP 距离，返回平滑值
class DistanceKalman {
public:
    // 构造函数：初始化状态、测量、噪声参数
    DistanceKalman();

    // 每帧调用：输入 PnP 测到的原始距离 z（单位 mm），返回平滑后的距离
    double update(double z);

    // 重置滤波器（目标切换/丢失后重新开始）
    void reset();

private:
    cv::KalmanFilter kf_;       // OpenCV 卡尔曼滤波器对象
    cv::Mat state_;             // 状态向量 [距离, 速度]
    cv::Mat measurement_;       // 测量值 [距离]
    bool initialized_;          // 是否已经初始化
};

} // namespace armor
