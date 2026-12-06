// ============================================================
//  ArmorVision - PnP 测距模块（C++ 工程化版）
//  实现文件 pnp_solver.cpp
// ============================================================

#include "pnp_solver.h"

namespace armor {

std::vector<cv::Point3d> buildArmorPoints3D(double widthMM, double heightMM) {
    double halfW = widthMM / 2.0;
    double halfH = heightMM / 2.0;

    std::vector<cv::Point3d> pts;
    pts.push_back(cv::Point3d(-halfW, -halfH, 0.0));  // 左上
    pts.push_back(cv::Point3d( halfW, -halfH, 0.0));  // 右上
    pts.push_back(cv::Point3d( halfW,  halfH, 0.0));  // 右下
    pts.push_back(cv::Point3d(-halfW,  halfH, 0.0));  // 左下
    return pts;
}

std::vector<cv::Point2d> projectPoints(const std::vector<cv::Point3d>& pts3D,
                                       const CameraIntrinsics& cam,
                                       double tx, double ty, double tz) {
    std::vector<cv::Point2d> pts2D;
    pts2D.reserve(pts3D.size());

    for (const auto& p : pts3D) {
        // 从板子自身坐标系 -> 相机坐标系
        double Xc = p.x + tx;
        double Yc = p.y + ty;
        double Zc = tz;  // 板子 z=0，所以相机坐标 Z 就是 tz（距离）

        // 投影公式
        double u = cam.fx * (Xc / Zc) + cam.cx;
        double v = cam.fy * (Yc / Zc) + cam.cy;
        pts2D.push_back(cv::Point2d(u, v));
    }
    return pts2D;
}

bool solvePnp(const std::vector<cv::Point3d>& pts3D,
              const std::vector<cv::Point2d>& pts2D,
              const CameraIntrinsics& cam,
              cv::Mat& rvec, cv::Mat& tvec) {
    cv::Mat K = cam.toMatrix();
    cv::Mat dist = cv::Mat::zeros(4, 1, CV_64F);  // 无畸变（全 0）
    return cv::solvePnP(pts3D, pts2D, K, dist, rvec, tvec);
}

}  // namespace armor
