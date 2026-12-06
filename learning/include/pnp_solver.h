// ============================================================
//  ArmorVision - PnP 测距模块（C++ 工程化版）
//  头文件 pnp_solver.h
//
//  功能：假设一个场景（装甲板放在已知距离），用 solvePnP
//        从 2D 角点反推距离，对比误差，验证测距逻辑。
//
//  这是「解算阶段」：已知焦距 -> 反推距离（相似三角形倒着用）
// ============================================================

#ifndef ARMORVISION_PNP_SOLVER_H
#define ARMORVISION_PNP_SOLVER_H

#include <opencv2/opencv.hpp>
#include <opencv2/calib3d.hpp>
#include <vector>

namespace armor {

// ---------- 相机内参 ----------
// 真实标定后，把这里 4 个数换成标定结果（fx, fy, cx, cy）。
// 现在先用「模拟内参」验证逻辑：分辨率 640x480，焦距 600，光心在中心。
struct CameraIntrinsics {
    double fx = 600.0;
    double fy = 600.0;
    double cx = 320.0;
    double cy = 240.0;

    // 转成 3x3 内参矩阵 K
    cv::Mat toMatrix() const {
        return (cv::Mat_<double>(3, 3) <<
                fx, 0,  cx,
                0,  fy, cy,
                0,  0,  1);
    }
};

// ---------- 装甲板 3D 角点 ----------
// RoboMaster 大装甲板：宽 125mm，高 55mm。
// 4 个角点，原点取板子中心，顺序：左上、右上、右下、左下（逆时针）。
// 返回 vector<cv::Point3d>，z 坐标都是 0（在板子自身平面上）。
std::vector<cv::Point3d> buildArmorPoints3D(double widthMM = 125.0,
                                            double heightMM = 55.0);

// ---------- 投影 3D -> 2D ----------
// 投影公式（相似三角形正着用）：
//     u = fx * (X / Z) + cx
//     v = fy * (Y / Z) + cy
// 把板子从自身坐标系平移到相机坐标系：
//     Xc = X + tx,  Yc = Y + ty,  Zc = tz（tz 就是距离）
// 返回 vector<cv::Point2d>（像素坐标）。
std::vector<cv::Point2d> projectPoints(const std::vector<cv::Point3d>& pts3D,
                                       const CameraIntrinsics& cam,
                                       double tx, double ty, double tz);

// ---------- solvePnP 反推 ----------
// 从 2D 角点反推板子相对相机的位姿。
// 输出 rvec（旋转向量）、tvec（平移向量），tvec[2] 就是距离 d。
// 返回 solvePnP 是否成功。
bool solvePnp(const std::vector<cv::Point3d>& pts3D,
              const std::vector<cv::Point2d>& pts2D,
              const CameraIntrinsics& cam,
              cv::Mat& rvec, cv::Mat& tvec);

}  // namespace armor

#endif  // ARMORVISION_PNP_SOLVER_H
