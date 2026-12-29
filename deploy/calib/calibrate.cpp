// ============================================================
// calibrate.cpp —— 相机标定程序
//
// 用途：用棋盘格照片标定相机，输出内参 K 和畸变系数 dist。
//       标定结果写入 deploy/config/camera_params.yaml，
//       供 pnp_solver 读取，替换掉模拟内参。
//
// 用法：
//   1. 把棋盘格照片放进本目录下的 images/ 文件夹（jpg/png/bmp）
//   2. 改下面的 CHESS_W / CHESS_H / SQUARE_SIZE_MM 三个参数
//   3. 编译运行，自动输出 K 和 dist，并保存到 config/camera_params.yaml
//
// 三个必须改的参数（在下面 CONFIG 区）：
//   CHESS_W = 棋盘格内角点的列数（每行几个角点）
//   CHESS_H = 棋盘格内角点的行数（每列几个角点）
//   SQUARE_SIZE_MM = 每格边长（毫米，用卡尺量准）
//
// 拍照要求（决定标定质量）：
//   - 至少 15~20 张，30 张更好
//   - 不同角度、不同距离（正、斜、左右转、上下倾、远近）
//   - 棋盘格要出现在画面各个位置（左上/右下/中间/边缘）
//   - 画面要清晰，不能糊
//
// 质量判据：
//   重投影误差 < 0.5 像素 = 优秀；< 1.0 像素 = 合格；> 1 建议重拍
// ============================================================
#include <opencv2/opencv.hpp>
#include <opencv2/calib3d.hpp>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>

// ==================== CONFIG 区（必须改）====================
const int    CHESS_W        = 8;      // 棋盘格内角点列数（每行角点数）
const int    CHESS_H        = 6;      // 棋盘格内角点行数（每列角点数）
const float  SQUARE_SIZE_MM = 25.0f;  // 每格边长（毫米，卡尺量准！）

const std::string IMAGE_DIR = "images";                 // 照片文件夹
const std::string OUTPUT_PATH = "../config/camera_params.yaml"; // 输出配置
// ============================================================

// 递归找某个目录下所有图片文件
static std::vector<std::string> listImages(const std::string& dir) {
    std::vector<std::string> files;
    std::vector<cv::String> found;
    cv::glob(dir + "/*.jpg",  found, false);
    cv::glob(dir + "/*.png",  found, false);
    cv::glob(dir + "/*.bmp",  found, false);
    cv::glob(dir + "/*.jpeg", found, false);
    for (const auto& f : found) files.push_back(f);
    return files;
}

int main() {
    // ---------- 1. 棋盘格 3D 世界坐标（Z=0 平面）----------
    std::vector<cv::Point3f> obj;
    for (int h = 0; h < CHESS_H; h++) {
        for (int w = 0; w < CHESS_W; w++) {
            // 每格 SQUARE_SIZE_MM，单位毫米（和 PnP 的 mm 一致）
            obj.push_back(cv::Point3f(w * SQUARE_SIZE_MM, h * SQUARE_SIZE_MM, 0.0f));
        }
    }

    // ---------- 2. 读入所有照片，找角点 ----------
    std::vector<std::string> files = listImages(IMAGE_DIR);
    if (files.empty()) {
        std::cerr << "[ERROR] images/ 文件夹里没找到图片（jpg/png/bmp/jpeg）" << std::endl;
        std::cerr << "        请把棋盘格照片放进 " << IMAGE_DIR << " 目录" << std::endl;
        return -1;
    }
    std::cout << "找到 " << files.size() << " 张照片" << std::endl;

    std::vector<std::vector<cv::Point3f>> objPoints;  // 每张图的世界坐标（都一样）
    std::vector<std::vector<cv::Point2f>> imgPoints;  // 每张图的像素角点

    cv::Size pattern(CHESS_W, CHESS_H);
    int success = 0;
    cv::Size imageSize;

    for (const auto& f : files) {
        cv::Mat img = cv::imread(f, cv::IMREAD_GRAYSCALE);
        if (img.empty()) {
            std::cout << "  [跳过] 读图失败: " << f << std::endl;
            continue;
        }
        imageSize = img.size();

        std::vector<cv::Point2f> corners;
        // 找棋盘格角点
        bool found = cv::findChessboardCorners(img, pattern, corners,
            cv::CALIB_CB_ADAPTIVE_THRESH | cv::CALIB_CB_NORMALIZE_IMAGE);
        if (!found) {
            std::cout << "  [未找到] " << f << "（换角度/更清晰再拍）" << std::endl;
            continue;
        }

        // 亚像素精化：让角点位置更准，提升标定精度
        cv::cornerSubPix(img, corners, cv::Size(11, 11), cv::Size(-1, -1),
            cv::TermCriteria(cv::TermCriteria::EPS + cv::TermCriteria::COUNT, 30, 0.001));

        objPoints.push_back(obj);
        imgPoints.push_back(corners);
        success++;
    }

    std::cout << "成功识别角点 " << success << " / " << files.size() << " 张" << std::endl;
    if (success < 10) {
        std::cerr << "[ERROR] 有效照片太少（<10 张），标定会不准，请重拍更多角度" << std::endl;
        return -1;
    }

    // ---------- 3. 标定 ----------
    cv::Mat K, dist;
    std::vector<cv::Mat> rvecs, tvecs;
    double rms = cv::calibrateCamera(objPoints, imgPoints, imageSize,
                                     K, dist, rvecs, tvecs);

    // ---------- 4. 输出结果 ----------
    std::cout << "\n==================== 标定结果 ====================" << std::endl;
    std::cout << "重投影误差 RMS = " << std::fixed << std::setprecision(4)
              << rms << " 像素";
    if (rms < 0.5)      std::cout << "  (优秀)";
    else if (rms < 1.0) std::cout << "  (合格)";
    else                std::cout << "  (偏大，建议重拍)";
    std::cout << std::endl;

    std::cout << "\n内参矩阵 K =\n" << K << std::endl;
    std::cout << "畸变系数 dist = " << dist << std::endl;

    std::cout << "\n----- 复制到 pnp_solver 用 -----" << std::endl;
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "fx=" << K.at<double>(0, 0) << "  fy=" << K.at<double>(1, 1) << std::endl;
    std::cout << "cx=" << K.at<double>(0, 2) << "  cy=" << K.at<double>(1, 2) << std::endl;

    // ---------- 5. 保存到 yaml 配置 ----------
    std::ofstream out(OUTPUT_PATH);
    if (!out.is_open()) {
        std::cerr << "[WARN] 无法写入 " << OUTPUT_PATH
                  << "，上面打印的值请手动记下" << std::endl;
        return 0;
    }
    out << "# 相机标定参数（由 calibrate.cpp 自动生成）\n";
    out << "# 单位：焦距/光心=像素，畸变=无量纲\n";
    out << "fx: " << K.at<double>(0, 0) << "\n";
    out << "fy: " << K.at<double>(1, 1) << "\n";
    out << "cx: " << K.at<double>(0, 2) << "\n";
    out << "cy: " << K.at<double>(1, 2) << "\n";
    out << "k1: " << dist.at<double>(0) << "\n";
    out << "k2: " << dist.at<double>(1) << "\n";
    out << "p1: " << dist.at<double>(2) << "\n";
    out << "p2: " << dist.at<double>(3) << "\n";
    out << "k3: " << dist.at<double>(4) << "\n";
    out.close();

    std::cout << "\n已保存到: " << OUTPUT_PATH << std::endl;
    std::cout << "标定完成！接下来把 pnp_solver 改成读这个文件即可。" << std::endl;
    return 0;
}
