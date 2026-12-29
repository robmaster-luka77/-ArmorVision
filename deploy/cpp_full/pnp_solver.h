// ============================================================
// pnp_solver.h —— PnP 测距模块（头文件）
//
// 职责：把「装甲板 4 个角点的 2D 像素坐标」反推出「相机离板子多远」。
// 这就是你之前吃透的 PnP 测距，现在封装成可复用的模块。
//
// 三个核心概念（复习）：
//   1. 内参 K：相机"视力参数" fx/fy/cx/cy（先用模拟值，标定后替换）
//   2. 3D 角点：装甲板真实尺寸刻出的"尺子"（尺寸做成可配置，不写死）
//   3. solvePnP：把 2D 角点倒着解出距离（tvec[2]）
//
// 重要：本模块不写死任何参数。内参和装甲板尺寸都由外部传入，
//       集中在一个「CameraParams 配置结构体」里，改配置不碰代码。
// ============================================================
#pragma once

#include <opencv2/opencv.hpp>
#include <vector>
#include <string>

namespace armor {

// ---- 相机参数配置（集中管理，可标定后覆盖）----
// 所有可调参数都在这一个结构体里，main 里创建后传进来。
struct CameraParams {
    // 内参 K
    double fx = 600.0;   // 焦距（像素），标定后替换
    double fy = 600.0;
    double cx = 320.0;   // 光心（像素），标定后替换
    double cy = 240.0;

    // 畸变系数（标定后替换；默认全 0 = 不去畸变）
    double k1 = 0.0, k2 = 0.0, p1 = 0.0, p2 = 0.0, k3 = 0.0;

    // 装甲板尺寸（mm）—— 不写死，按真机/规则配置
    double armorWidthMm  = 125.0;   // 标准大装甲板宽
    double armorHeightMm = 55.0;    // 标准大装甲板高
    // 校内赛规则尺寸是 141x125，真机确认后改上面两个值即可
};

// ---- 从配置结构体生成 3x3 内参矩阵 K ----
cv::Mat makeIntrinsics(const CameraParams& p);

// ---- 从配置结构体生成畸变系数向量 dist ----
cv::Mat makeDistCoeffs(const CameraParams& p);

// ---- 装甲板 4 个角点的 3D 坐标 ----
// 尺寸从配置传入，不再写死。原点在板子中心，
// 顺序：左上、左下、右下、右上（与 YOLO 模型角点顺序一致）。
std::vector<cv::Point3d> buildArmorPoints3D(double widthMm, double heightMm);

// ---- PnP 测距核心 ----
// 输入：4 个 3D 角点 + 4 个 2D 像素角点 + 内参 K + 畸变系数 dist
// 输出：rvec(姿态，暂不用)、tvec(位置，tvec[2] 就是距离，单位 mm)
void solvePnp(const std::vector<cv::Point3d>& pts3d,
              const std::vector<cv::Point2d>& pts2d,
              const cv::Mat& K,
              const cv::Mat& dist,
              cv::Mat& rvec, cv::Mat& tvec);

} // namespace armor
