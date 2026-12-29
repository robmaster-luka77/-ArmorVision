// ============================================================
// kalman_filter.cpp —— 卡尔曼滤波模块（实现）
//
// 用 OpenCV 的 cv::KalmanFilter 类，平滑「距离」。
// 状态向量 = [距离, 速度]（2 维），测量 = [距离]（1 维）。
//
// 对照你今天学的四座山：
//   ① 为什么滤波：PnP 距离会跳，卡尔曼平滑它
//   ② 高斯/方差：状态协方差 P 就是"我对答案有多没底"
//   ③ 预测+更新：predict() 和 correct() 就是那两步
//   ④ 增益 K：OpenCV 内部自动算，不用手写
// ============================================================
#include "kalman_filter.h"

namespace armor {

DistanceKalman::DistanceKalman() : initialized_(false) {
    // ---------- 状态与测量维度 ----------
    // 状态：2 维 = [距离, 速度]
    // 测量：1 维 = [距离]（PnP 只测距离）
    kf_.init(2, 1, 0);

    // ---------- 状态转移矩阵 F ----------
    // 表示"下一帧 = 这一帧 + 速度 * dt"（匀速直线运动模型）
    // 假设两帧间隔 dt = 1（帧为单位），则：
    //   下一帧距离 = 距离 + 速度*1
    //   下一帧速度 = 速度
    // F = [ 1, 1 ]
    //     [ 0, 1 ]
    kf_.transitionMatrix = (cv::Mat_<float>(2, 2) <<
        1, 1,
        0, 1);

    // ---------- 测量矩阵 H ----------
    // 表示"我测量的是状态里的哪一项"——只测距离，不测速度。
    // H = [ 1, 0 ]  （取状态第 1 维 = 距离）
    kf_.measurementMatrix = (cv::Mat_<float>(1, 2) <<
        1, 0);

    // ---------- 噪声参数（这是今天重点讲的 R 和 Q）----------
    // 过程噪声 Q：运动模型有多不准（敌人车会变速，所以给一点噪声）
    // 测量噪声 R：PnP 测距有多不准（YOLO 角点有像素误差，给大一点）
    cv::setIdentity(kf_.processNoiseCov, cv::Scalar::all(1e-4));      // Q
    cv::setIdentity(kf_.measurementNoiseCov, cv::Scalar::all(1e1));   // R

    // 初始协方差 P：一开始"没底"，给大一点，让滤波器快速收敛
    cv::setIdentity(kf_.errorCovPost, cv::Scalar::all(1.0));

    // 状态初始值
    state_ = cv::Mat::zeros(2, 1, CV_32F);
    measurement_ = cv::Mat::zeros(1, 1, CV_32F);
}

double DistanceKalman::update(double z) {
    // ---------- 第一帧：先初始化状态，直接用测量值 ----------
    if (!initialized_) {
        kf_.statePost = (cv::Mat_<float>(2, 1) <<
            (float)z, 0);     // 距离=测量值，速度=0
        initialized_ = true;
        return z;             // 第一帧没有历史，直接返回测量值
    }

    // ---------- 第 1 步：预测 Predict ----------
    // 用"上一帧状态 + 运动模型 F"外推这一帧，方差变大
    cv::Mat prediction = kf_.predict();

    // ---------- 第 2 步：更新 Update ----------
    // 用"这一帧 PnP 测量值"修正预测，方差变小
    measurement_.at<float>(0) = (float)z;
    cv::Mat corrected = kf_.correct(measurement_);

    // ---------- 返回平滑后的距离 ----------
    // corrected 是 2 维 [距离, 速度]，取第 1 维 = 平滑距离
    return corrected.at<float>(0);
}

void DistanceKalman::reset() {
    initialized_ = false;
}

} // namespace armor
