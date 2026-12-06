// ============================================================
//  作业第 3 题：读取本地图片 + 本地视频，两个窗口分别显示
//
//  要求：
//    1. 读取任意本地图片、本地视频文件
//    2. 分别在两个独立窗口中显示，按任意键关闭所有窗口
//    3. 用 CMake 编译
// ============================================================

#include <opencv2/opencv.hpp>
#include <iostream>

using namespace cv;
using namespace std;

int main()
{
    // ---- 素材路径（相对路径，运行前请先 cd 到 homework3 目录）----
    string imagePath = "assets/frame_50.png";   // 本地图片（装甲板单帧）
    string videoPath = "assets/arm.avi";        // 本地视频（装甲板视频）

    // ---------- 第 1 步：读取本地图片 ----------
    Mat image = imread(imagePath, IMREAD_COLOR);
    if (image.empty()) {
        cout << "[ERROR] Cannot read image: " << imagePath << endl;
        return -1;
    }
    cout << "Image loaded: " << imagePath
         << "  size " << image.cols << "x" << image.rows << endl;

    // ---------- 第 2 步：打开本地视频 ----------
    VideoCapture cap(videoPath);
    if (!cap.isOpened()) {
        cout << "[ERROR] Cannot open video: " << videoPath << endl;
        return -1;
    }
    cout << "Video opened: " << videoPath << endl;

    // ---------- 第 3 步：两个窗口分别显示 ----------
    // 窗口 1：显示图片（固定一帧）
    namedWindow("Window 1 - Image", WINDOW_AUTOSIZE);
    imshow("Window 1 - Image", image);

    // 窗口 2：显示视频（逐帧循环播放）
    namedWindow("Window 2 - Video", WINDOW_AUTOSIZE);

    Mat frame;
    while (true) {
        cap >> frame;                 // 读视频的下一帧
        if (frame.empty()) {
            // 视频播完了，从头再播（循环播放）
            cap.set(CAP_PROP_POS_FRAMES, 0);
            continue;
        }

        imshow("Window 2 - Video", frame);   // 显示当前帧

        // 按任意键（含 ESC）退出，关闭所有窗口
        int key = waitKey(30);       // 每 30ms 刷新一帧（约 33 fps）
        if (key >= 0) {
            break;
        }
    }

    // ---------- 第 4 步：释放资源、关闭所有窗口 ----------
    cap.release();
    destroyAllWindows();
    cout << "Done. All windows closed." << endl;

    return 0;
}
