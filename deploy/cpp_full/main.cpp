// ============================================================
// main.cpp —— 主循环：把「YOLO → PnP → 卡尔曼」串成完整链路
//
// 整条链路（比赛自瞄的核心）：
//   摄像头读帧
//     -> YOLO pose 推理：得到「框 + 4 角点 + 类别 + 置信度」
//     -> 用 4 个角点做 PnP：反推距离（tvec[2]）
//     -> 卡尔曼滤波：平滑跳动的距离
//     -> 画框、画角点、写「原始距离 vs 平滑距离」
//
// 运行：
//   编译后运行 exe，画面里对准装甲板，实时看距离。
//   按 ESC 退出。
//
// 说明（重要）：
//   1. 相机内参现在是模拟值（600/600/320/240），真实标定后替换。
//   2. 装甲板尺寸现在是标准 125mm x 55mm，上真机用规则尺寸。
//   3. 这两个参数不准，距离只是"相对参考"，标定+真实尺寸后才准。
// ============================================================
#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

#include "armor_detector.h"
#include "pnp_solver.h"
#include "kalman_filter.h"

using namespace armor;

// ---------- 配置区（以后要改的都集中在这里）----------
const std::string MODEL_PATH = "D:/SmartRoboMaster/deploy/models/best.onnx";
const int   CAMERA_ID    = 0;      // 摄像头编号

// 敌方颜色：0 = 蓝色（我方红，打蓝），1 = 红色（我方蓝，打红），-1 = 两种都显示
const int   ENEMY_COLOR  = -1;

// 相机 + 装甲板参数（都做成可配置，不再写死）
// 说明：
//   1. 内参先用模拟值 600/600/320/240，标定后改这里或改配置文件
//   2. 装甲板尺寸默认标准大装甲板 125x55，校内赛规则是 141x125
armor::CameraParams CAM_PARAMS;
// -------------------------------------------------------

// 画"距离趋势对比条"：把每帧的 raw / smooth 画成随时间滚动的点
//   - raw    （绿点）：PnP 直接测的距离，会跳
//   - smooth （红点）：卡尔曼平滑后的距离，很稳
// 高度 160 像素，画在画面顶部，横向宽度撑满整个画面
static void drawTrend(cv::Mat& frame,
                      const std::vector<double>& rawHist,
                      const std::vector<double>& smHist,
                      bool kalmanOn) {
    int H = 160;                      // 趋势条高度
    int W = frame.cols;               // 趋势条宽度 = 画面宽度
    int pad = 15;                     // 上下留白（给数值留空间）

    // 背景（半透明黑）
    cv::rectangle(frame, cv::Rect(0, 0, W, H),
                  cv::Scalar(30, 30, 30), -1);

    // 计算纵轴范围（取 raw 和 smooth 里的最大最小值，留 20% 余量）
    double vmin = 1e9, vmax = -1e9;
    for (double v : rawHist)  { vmin = std::min(vmin, v); vmax = std::max(vmax, v); }
    for (double v : smHist)   { vmin = std::min(vmin, v); vmax = std::max(vmax, v); }
    if (vmax - vmin < 10.0) { double mid = (vmax + vmin) / 2.0; vmin = mid - 5; vmax = mid + 5; }

    auto toY = [&](double v) {
        double t = (v - vmin) / (vmax - vmin);       // 0~1
        return (int)(pad + (1.0 - t) * (H - 2 * pad)); // 上=大，下=小
    };
    auto toX = [&](int i) {
        if (rawHist.size() <= 1) return 0;
        return (int)((double)i / (rawHist.size() - 1) * (W - 1));
    };

    // 中线（0 基线可不管，这里画一条中间参考线便于看趋势）
    cv::line(frame, cv::Point(0, H / 2), cv::Point(W, H / 2),
             cv::Scalar(70, 70, 70), 1);

    // 画 raw（绿）
    for (int i = 1; i < (int)rawHist.size(); ++i) {
        cv::line(frame, cv::Point(toX(i - 1), toY(rawHist[i - 1])),
                        cv::Point(toX(i),     toY(rawHist[i])),
                 cv::Scalar(0, 255, 0), 2);
    }
    // 画 smooth（红）
    if (kalmanOn) {
        for (int i = 1; i < (int)smHist.size(); ++i) {
            cv::line(frame, cv::Point(toX(i - 1), toY(smHist[i - 1])),
                            cv::Point(toX(i),     toY(smHist[i])),
                     cv::Scalar(0, 0, 255), 2);
        }
    }

    // 图例 + 最新值
    std::string legend = "GREEN=raw(PnP)  RED=smooth(Kalman)";
    if (!kalmanOn) legend = "GREEN=raw(PnP)  [Kalman OFF -> press K]";
    cv::putText(frame, legend, cv::Point(10, 18),
                cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(255, 255, 255), 1);

    if (!rawHist.empty()) {
        std::string r = "raw=" + std::to_string((int)rawHist.back());
        cv::putText(frame, r, cv::Point(10, 38),
                    cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 0), 2);
    }
    if (kalmanOn && !smHist.empty()) {
        std::string s = "smooth=" + std::to_string((int)smHist.back());
        cv::putText(frame, s, cv::Point(10, 58),
                    cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 0, 255), 2);
    }
}

int main() {
    // ========== 1. 加载 YOLO 检测器 ==========
    std::cout << "[1/5] 加载 YOLO 模型..." << std::endl;
    ArmorDetector detector(MODEL_PATH);
    std::cout << "     模型加载成功" << std::endl;

    // ========== 2. 准备 PnP 的内参 + 3D 角点 ==========
    std::cout << "[2/5] 准备 PnP 内参 + 装甲板 3D 角点..." << std::endl;
    cv::Mat K = armor::makeIntrinsics(CAM_PARAMS);
    cv::Mat dist = armor::makeDistCoeffs(CAM_PARAMS);
    std::vector<cv::Point3d> armor3d = armor::buildArmorPoints3D(
        CAM_PARAMS.armorWidthMm, CAM_PARAMS.armorHeightMm);

    // ========== 3. 准备卡尔曼滤波器 ==========
    std::cout << "[3/5] 准备卡尔曼滤波器..." << std::endl;
    DistanceKalman kalman;

    // ========== 4. 打开摄像头 ==========
    std::cout << "[4/5] 打开摄像头..." << std::endl;
    cv::VideoCapture cap(CAMERA_ID);
    if (!cap.isOpened()) {
        std::cerr << "[ERROR] 摄像头打开失败，检查是否被占用" << std::endl;
        return -1;
    }

    std::cout << "[5/5] 启动实时测距，按 ESC 退出" << std::endl;
    std::cout << "      提示：对准装甲板实时看距离" << std::endl;
    std::cout << "      按键：K = 开/关卡尔曼  |  ESC = 退出" << std::endl;

    // 距离历史记录（画趋势对比条用）
    std::vector<double> rawHist;    // 原始距离历史
    std::vector<double> smHist;     // 平滑距离历史

    bool kalmanOn = true;           // 卡尔曼开关（默认开）

    cv::Mat frame;
    while (true) {
        cap >> frame;
        if (frame.empty()) break;

        // ---------- YOLO 检测 ----------
        std::vector<Detection> dets = detector.detect(frame);

        // ---------- 遍历每个装甲板（只画第一个，趋势条看第一个目标） ----------
        double curRaw = -1, curSm = -1;
        bool hasTarget = false;
        for (const Detection& d : dets) {
            // 敌方颜色过滤：ENEMY_COLOR>=0 时，只处理该颜色的目标
            if (ENEMY_COLOR >= 0 && d.classId != ENEMY_COLOR) continue;

            // 画框 + 角点
            cv::rectangle(frame, d.box, cv::Scalar(0, 255, 0), 2);
            for (const cv::Point2f& c : d.corners) {
                cv::circle(frame, c, 4, cv::Scalar(0, 255, 255), -1);
            }

            // ---------- PnP 测距 ----------
            if (d.corners.size() >= 4) {
                // 4 个角点 -> solvePnP
                std::vector<cv::Point2d> pts2d;
                for (const cv::Point2f& c : d.corners) {
                    pts2d.push_back(cv::Point2d(c.x, c.y));
                }
                cv::Mat rvec, tvec;
                solvePnp(armor3d, pts2d, K, dist, rvec, tvec);
                double distance = tvec.at<double>(2);   // Z = 距离（mm）

                // ---------- 卡尔曼平滑（可开关） ----------
                double smooth = kalmanOn ? kalman.update(distance) : distance;

                // ---------- 显示：raw vs smooth ----------
                std::string text = d.className + " " +
                                   std::to_string(d.confidence).substr(0, 4) +
                                   " | raw " + std::to_string((int)distance) +
                                   "mm | smooth " + std::to_string((int)smooth) + "mm";

                cv::putText(frame, text,
                            cv::Point(d.box.x, d.box.y - 10),
                            cv::FONT_HERSHEY_SIMPLEX, 0.55,
                            cv::Scalar(0, 255, 0), 2);

                // 记录第一个目标的距离，供趋势条使用
                if (!hasTarget) {
                    curRaw = distance;
                    curSm  = smooth;
                    hasTarget = true;
                }
            }
        }

        // ---------- 记录历史，画趋势对比条 ----------
        if (hasTarget) {
            rawHist.push_back(curRaw);
            smHist.push_back(curSm);
            if (rawHist.size() > 400) {   // 最多记 400 帧，防止无限增长
                rawHist.erase(rawHist.begin());
                smHist.erase(smHist.begin());
            }
        }
        drawTrend(frame, rawHist, smHist, kalmanOn);

        // ---------- 状态提示 ----------
        std::string stateTxt = kalmanOn ? "Kalman: ON  (press K to toggle)"
                                        : "Kalman: OFF (press K to toggle)";
        cv::putText(frame, stateTxt, cv::Point(10, frame.rows - 12),
                    cv::FONT_HERSHEY_SIMPLEX, 0.55,
                    kalmanOn ? cv::Scalar(0, 255, 0) : cv::Scalar(0, 165, 255), 2);

        cv::imshow("ArmorVision - YOLO + PnP + Kalman", frame);

        // ---------- 按键处理 ----------
        int key = cv::waitKey(1);
        if (key == 27) break;              // ESC 退出
        if (key == 'k' || key == 'K') {    // K 切换卡尔曼开关
            kalmanOn = !kalmanOn;
            if (!kalmanOn) {
                kalman.reset();            // 关掉时重置，重开后从新目标重新收敛
            }
            std::cout << (kalmanOn ? "[卡尔曼] 开" : "[卡尔曼] 关") << std::endl;
        }
    }

    cap.release();
    cv::destroyAllWindows();
    return 0;
}
