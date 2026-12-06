// ============================================================
//  armor_detect.cpp - 摄像头实时识别红色灯条（HSV 实战）
//
//  目标：把第7题学的"通道/颜色"落到 RoboMaster 实战。
//  流程（标准三步）：
//    1) BGR -> HSV   （换坐标系，抗光照更稳）
//    2) inRange 双段阈值抓红（H: 0-20 与 170-180 两段合并）
//    3) 找到红色区域，画框标出来
//
//  四个窗口并排看过程：
//    [Camera]     原图
//    [HSV-H]      HSV 的 H 通道（色相，红色在 0 附近 = 黑/白两端的值）
//    [Mask]       inRange 二值结果（白=抓到的红色）
//    [Result]     最终在原图上画框
//
//  运行：esc 退出
// ============================================================
#include <opencv2/opencv.hpp>
#include <iostream>

using namespace cv;
using namespace std;

int main() {
    VideoCapture cap(0);
    if (!cap.isOpened()) {
        cout << "[ERROR] Cannot open camera" << endl;
        return -1;
    }
    cout << "Camera opened. Press ESC to quit." << endl;

    Mat frame, hsv, mask, h_channel;

    while (true) {
        cap >> frame;
        if (frame.empty()) break;

        // 1. BGR -> HSV
        cvtColor(frame, hsv, COLOR_BGR2HSV);

        // 2. 双段阈值抓红：H 在 0-20 或 170-180
        //    （红色在色环首尾相连，所以要抓两段再合并）
        Mat mask1, mask2;
        inRange(hsv, Scalar(0,   60, 60), Scalar(20,  255, 255), mask1);   // 低段红
        inRange(hsv, Scalar(170, 60, 60), Scalar(180, 255, 255), mask2);   // 高段红
        mask = mask1 | mask2;   // 合并两段

        // 显示 HSV 的 H 通道（0-180 直接显示，红色区域会出现在两端）
        h_channel = hsv.clone();
        // 只取 H 通道显示
        Mat h_view;
        extractChannel(hsv, h_view, 0);

        // 3. 找轮廓、画框
        Mat result = frame.clone();
        vector<vector<Point>> contours;
        findContours(mask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
        for (size_t i = 0; i < contours.size(); i++) {
            double area = contourArea(contours[i]);
            if (area < 50) continue;   // 过滤小噪点
            Rect r = boundingRect(contours[i]);
            // 灯条特征：窄长条（高 > 宽），过滤掉大块杂物
            if (r.height < r.width) continue;
            rectangle(result, r, Scalar(0, 255, 0), 2);
        }

        imshow("Camera", frame);
        imshow("HSV-H (hue)", h_view);
        imshow("Mask (red)", mask);
        imshow("Result", result);

        if (waitKey(30) == 27) break;   // ESC
    }

    destroyAllWindows();
    return 0;
}
