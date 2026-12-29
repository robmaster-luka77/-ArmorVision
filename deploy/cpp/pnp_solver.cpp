// ============================================================
// PnP 测距（C++ 版）—— 决定测距的核心代码
// 对应 Python 的 pnp_solver.py，逻辑完全一样，只是 C++ 语法
// ============================================================
// 整条逻辑链：
//   1. 加载相机内参 K
//   2. 给定装甲板 4 个角点的 3D 坐标（真实尺寸）
//   3. 用投影公式把 3D 拍到 2D（模拟相机"看到"什么）
//   4. 用 cv::solvePnP 从 2D 反推距离，对比误差
// ============================================================

#include <opencv2/opencv.hpp>   // 引入 OpenCV（solvePnP、Mat、Point3d 都在这）
#include <iostream>              // 打印输出（cout）
#include <iomanip>               // 控制小数位数（setprecision）
#include <vector>                // vector 容器（存 4 个点）

using namespace cv;    // 这样写 Mat、solvePnP 不用加 cv:: 前缀
using namespace std;   // 这样写 cout、endl 不用加 std:: 前缀


// ============================================================
// 第 1 步：相机内参 K
// ============================================================
// 【难点①】内参是什么：相机出厂就固定的属性，跟外面世界无关。
//   fx, fy = 焦距（像素），决定"放大倍率"
//   cx, cy = 光心（像素），画面正中心
// 【难点②】Mat 是 OpenCV 的"矩阵"类型，相当于 Python 的 np.array。
// 【难点③】现在这 4 个数是假的（模拟值），真实值要靠相机标定。
Mat load_camera_intrinsics() {
    double fx = 600.0, fy = 600.0;   // 焦距（像素）
    double cx = 320.0, cy = 240.0;   // 光心（640x480 画面正中心）

    // Mat_<double>(3,3) << ... 是构造 3x3 矩阵的简洁写法
    // 等价于 Python 里的：
    //   K = np.array([[fx,0,cx],[0,fy,cy],[0,0,1]])
    Mat K = (Mat_<double>(3, 3) <<
        fx, 0,  cx,
        0,  fy, cy,
        0,  0,  1);
    return K;   // 返回内参矩阵
}


// ============================================================
// 第 2 步：装甲板 4 个角点的 3D 坐标（真实尺寸）
// ============================================================
// 【难点④】RoboMaster 大装甲板：宽 125mm，高 55mm（规则手册定死）。
// 【难点⑤】原点取在"板子中心"，所以角点就是"±一半尺寸"。
// 【难点⑥】z 全是 0，因为板子是平的，角点都在同一平面。
// 【难点⑦】Point3d 是 OpenCV 的"三维点"类型，有 .x .y .z 三个成员。
vector<Point3d> build_armor_points_3d(double width_mm = 125.0,
                                      double height_mm = 55.0) {
    double half_w = width_mm / 2.0;    // 宽的一半
    double half_h = height_mm / 2.0;   // 高的一半

    // vector 是"动态数组"，这里存 4 个三维点
    vector<Point3d> pts = {
        Point3d(-half_w, -half_h, 0),   // 左上
        Point3d( half_w, -half_h, 0),   // 右上
        Point3d( half_w,  half_h, 0),   // 右下
        Point3d(-half_w,  half_h, 0),   // 左下
    };
    return pts;
}


// ============================================================
// 第 3 步：投影 3D -> 2D（模拟相机看到什么）
// ============================================================
// 【难点⑧】投影公式（相似三角形正着用）：
//     u = fx * (X / Z) + cx
//     v = fy * (Y / Z) + cy
// 【难点⑨】这里的 X/Z 就是"近大远小"的来源：距离 Z 越大，除出来的越小。
// 【难点⑩】本函数只用于"验证"：自己造数据，比赛时这个角色由 YOLO 替代。
vector<Point2d> project_points(const vector<Point3d>& pts3d,
                               const Mat& K,
                               double tx, double ty, double tz) {
    // K.at<double>(行, 列) 是"从矩阵里取某个元素"的写法
    double fx = K.at<double>(0, 0);   // 第0行第0列 = fx
    double fy = K.at<double>(1, 1);   // 第1行第1列 = fy
    double cx = K.at<double>(0, 2);   // 第0行第2列 = cx
    double cy = K.at<double>(1, 2);   // 第1行第2列 = cy

    vector<Point2d> pts2d;   // 存结果的 4 个二维点
    for (const auto& p : pts3d) {      // 遍历 4 个 3D 角点
        double Xc = p.x + tx;          // 平移：把点挪到相机面前 tx 处
        double Yc = p.y + ty;
        double Zc = tz;                // tz 就是距离（深度）

        double u = fx * (Xc / Zc) + cx;   // 投影成像素列号
        double v = fy * (Yc / Zc) + cy;   // 投影成像素行号
        pts2d.push_back(Point2d(u, v));   // 存进结果
    }
    return pts2d;
}


// ============================================================
// 第 4 步：solvePnP 从 2D 反推距离（决定测距的核心！）
// ============================================================
// 【难点⑪】这是整个测距的"大脑"，但只有一行调用。
//   它把第 3 步的投影公式"倒过来解"：已知 2D 像素 + 3D 尺寸 + 内参，
//   反推出装甲板的位置（tvec）和姿态（rvec）。
// 【难点⑫】C++ 和 Python 的关键区别：
//   Python 用返回值拿结果： rvec, tvec = cv2.solvePnP(...)
//   C++ 用"传引用"拿结果：   solvePnP(..., rvec, tvec)
//   也就是 rvec、tvec 先声明成空的，函数把结果"填进去"。
void solve_pnp(const vector<Point3d>& pts3d,
               const vector<Point2d>& pts2d,
               const Mat& K,
               Mat& rvec, Mat& tvec) {
    // noArray() 表示"无畸变系数"，对应 Python 里 dist=None
    solvePnP(pts3d, pts2d, K, noArray(), rvec, tvec);
}


// ============================================================
// 主流程：设一个"真实答案"，反推后对比
// ============================================================
int main() {
    Mat K = load_camera_intrinsics();
    vector<Point3d> armor_3d = build_armor_points_3d(125.0, 55.0);

    // ---- 这里是"真实答案"（你可以改）----
    double TRUE_Z  = 1500.0;   // 真实距离（毫米）
    double TRUE_TX = 100.0;    // 真实水平偏移
    double TRUE_TY = -20.0;    // 真实垂直偏移
    // -------------------------------------

    // 正着投影：3D -> 2D（假装相机拍到了）
    vector<Point2d> pts2d = project_points(armor_3d, K,
                                           TRUE_TX, TRUE_TY, TRUE_Z);

    // 倒着解：solvePnP 反推距离
    Mat rvec, tvec;   // 先声明空的，函数会把结果填进去
    solve_pnp(armor_3d, pts2d, K, rvec, tvec);

    // 【难点⑬】从 tvec 里取结果。tvec 是 3x1 的矩阵，三个数：
    //   tvec.at<double>(0) = 水平偏移 X
    //   tvec.at<double>(1) = 垂直偏移 Y
    //   tvec.at<double>(2) = 距离 Z（这就是我们要测的距离！）
    double est_x = tvec.at<double>(0);
    double est_y = tvec.at<double>(1);
    double est_z = tvec.at<double>(2);

    // 打印：对比"反推值 vs 真实值"，误差应该接近 0
    cout << fixed << setprecision(4);   // 固定小数点，保留 4 位
    cout << "距离 Z : 真实 " << TRUE_Z  << " mm  vs  反推 " << est_z
         << " mm   误差 " << abs(est_z - TRUE_Z) << " mm" << endl;
    cout << "水平 X : 真实 " << TRUE_TX << " mm  vs  反推 " << est_x
         << " mm   误差 " << abs(est_x - TRUE_TX) << " mm" << endl;
    cout << "垂直 Y : 真实 " << TRUE_TY << " mm  vs  反推 " << est_y
         << " mm   误差 " << abs(est_y - TRUE_TY) << " mm" << endl;

    return 0;
}
