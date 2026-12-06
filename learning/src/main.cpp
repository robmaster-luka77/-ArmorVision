// ============================================================
//  ArmorVision - PnP 测距模块（C++ 工程化版）
//  主程序 main.cpp：演示完整流程 + 可调参数验证
//
//  用法：
//    ./pnp_demo           使用默认参数（Z=1500mm）
//    ./pnp_demo 3000      自定义距离为 3000mm
// ============================================================

#include <opencv2/opencv.hpp>
#include <opencv2/calib3d.hpp>
#include <iostream>
#include <iomanip>
#include <cstdlib>

#include "pnp_solver.h"

using namespace std;
using namespace armor;

int main(int argc, char** argv) {
    // ---------- 可调参数（这里是你要改的「真实答案」） ----------
    double TRUE_Z  = 1500.0;   // 真实距离（毫米）
    double TRUE_TX = 100.0;    // 真实水平偏移
    double TRUE_TY = -20.0;    // 真实垂直偏移

    // 支持命令行传参：./pnp_demo 3000  -> 距离改成 3000
    if (argc >= 2) {
        TRUE_Z = atof(argv[1]);
    }
    if (argc >= 3) TRUE_TX = atof(argv[2]);
    if (argc >= 4) TRUE_TY = atof(argv[3]);
    // ------------------------------------------------------------

    cout << fixed << setprecision(2);
    cout << "========================================================" << endl;
    cout << "ArmorVision - PnP 测距（C++ 工程化版）" << endl;
    cout << "========================================================" << endl;

    // 第 1 步：相机内参
    CameraIntrinsics cam;
    cout << "内参矩阵 K:" << endl << cam.toMatrix() << endl;

    // 第 2 步：装甲板 3D 角点
    vector<cv::Point3d> armor3D = buildArmorPoints3D(125.0, 55.0);
    cout << "\n【答案】板子真实放在：Z=" << TRUE_Z
         << "mm, X=" << TRUE_TX << "mm, Y=" << TRUE_TY << "mm" << endl;

    // 第 3 步：正着投影 3D -> 2D（模拟相机看到什么）
    vector<cv::Point2d> pts2D = projectPoints(armor3D, cam, TRUE_TX, TRUE_TY, TRUE_Z);

    cout << "\n相机『看到』的 2D 角点（像素）:" << endl;
    for (const auto& p : pts2D) {
        cout << "  (" << p.x << ", " << p.y << ")" << endl;
    }
    // 算图上像素宽度（验证相似三角形）
    double pixelW = pts2D[1].x - pts2D[0].x;
    cout << "  -> 图上像素宽度 ≈ " << pixelW
         << " px（相似三角形：f*W/Z = " << cam.fx * 125.0 / TRUE_Z << " px）" << endl;

    // 第 4 步：solvePnP 反推
    cv::Mat rvec, tvec;
    bool ok = solvePnp(armor3D, pts2D, cam, rvec, tvec);

    if (!ok) {
        cerr << "[ERROR] solvePnP 失败！" << endl;
        return -1;
    }

    double estX = tvec.at<double>(0);
    double estY = tvec.at<double>(1);
    double estZ = tvec.at<double>(2);

    cout << "\n========================================================" << endl;
    cout << "【验收】反推 vs 真实" << endl;
    cout << "========================================================" << endl;
    cout << "  距离 Z : 真实 " << setw(8) << TRUE_Z << " mm  vs  反推 " << setw(8) << estZ
         << " mm   误差 " << abs(estZ - TRUE_Z) << " mm" << endl;
    cout << "  水平 X : 真实 " << setw(8) << TRUE_TX << " mm  vs  反推 " << setw(8) << estX
         << " mm   误差 " << abs(estX - TRUE_TX) << " mm" << endl;
    cout << "  垂直 Y : 真实 " << setw(8) << TRUE_TY << " mm  vs  反推 " << setw(8) << estY
         << " mm   误差 " << abs(estY - TRUE_TY) << " mm" << endl;

    // 旋转矩阵（正对时应接近单位阵）
    cv::Mat R;
    cv::Rodrigues(rvec, R);
    cout << "\n旋转矩阵 R（正对时应接近单位阵）:" << endl << R << endl;

    cout << "\n思考：./pnp_demo 3000 跑一次，图上像素宽度会怎么变？" << endl;

    return 0;
}
