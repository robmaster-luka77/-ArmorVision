// ============================================================
// pnp_solver.cpp —— PnP 测距模块（实现）
//
// 逐行对应你之前学的 pnp_solver.cpp，逻辑完全一致。
// 唯一变化：拆成 .h/.cpp，方便主循环调用。
// ============================================================
#include "pnp_solver.h"

namespace armor {

// ---------- 第 1 步：从配置生成内参矩阵 K ----------
cv::Mat makeIntrinsics(const CameraParams& p) {
    cv::Mat K = (cv::Mat_<double>(3, 3) <<
        p.fx, 0,    p.cx,
        0,    p.fy, p.cy,
        0,    0,    1);
    return K;
}

// ---------- 从配置生成畸变系数向量 dist ----------
cv::Mat makeDistCoeffs(const CameraParams& p) {
    // OpenCV 标准 5 参数畸变模型：[k1, k2, p1, p2, k3]
    cv::Mat dist = (cv::Mat_<double>(5, 1) <<
        p.k1, p.k2, p.p1, p.p2, p.k3);
    return dist;
}

// ---------- 第 2 步：装甲板 4 个角点的 3D 坐标 ----------
std::vector<cv::Point3d> buildArmorPoints3D(double widthMm, double heightMm) {
    double halfW = widthMm  / 2.0;   // 半宽
    double halfH = heightMm / 2.0;   // 半高

    // 顺序必须和 YOLO 模型输出的 4 个角点顺序严格一致！
    // 模型（sjtu4 数据集）的顺序是：LT 左上 -> LB 左下 -> RB 右下 -> RT 右上
    std::vector<cv::Point3d> pts = {
        cv::Point3d(-halfW, -halfH, 0),   // [0] LT 左上
        cv::Point3d(-halfW,  halfH, 0),   // [1] LB 左下
        cv::Point3d( halfW,  halfH, 0),   // [2] RB 右下
        cv::Point3d( halfW, -halfH, 0),   // [3] RT 右上
    };
    return pts;
}

// ---------- 第 3 步：solvePnP 反推距离 ----------
void solvePnp(const std::vector<cv::Point3d>& pts3d,
              const std::vector<cv::Point2d>& pts2d,
              const cv::Mat& K,
              const cv::Mat& dist,
              cv::Mat& rvec, cv::Mat& tvec) {
    // OpenCV 的 solvePnP：
    //   pts3d = 尺子（真实 3D 角点）
    //   pts2d = 照片里的影子（2D 像素角点）
    //   K     = 相机内参
    //   dist  = 畸变系数（标定后传入，去掉镜头畸变）
    //   rvec/tvec = 结果盒子（姿态 / 位置）
    cv::solvePnP(pts3d, pts2d, K, dist, rvec, tvec);
}

} // namespace armor
