// ============================================================
//  armor_tune.cpp - 可拖动滑块实时调 HSV 阈值（抓红色）
//
//  目标：让你亲手拖滑块，看懂"阈值太严会漏检、太松会误检"。
//
//  窗口：
//    [Tune]  原图 + 绿色框（抓到的大块红）+ 蓝色框（窄长灯条）
//    [Mask]  inRange 二值结果（白 = 当前阈值抓到的红色）
//
//  滑块（在 Tune 窗口上拖动）：
//    H_min  -> 红色色相下限（默认 0）
//    H_max  -> 红色色相上限（默认 20，另有 170-180 高段固定合并）
//    S_min  -> 饱和度下限（关键！调低它，粉红/浅红就能进来）
//    V_min  -> 亮度下限
//
//  记住上一轮实验的问题：红白格子衬衫因为 S_min=60 太严漏检了。
//  把 S_min 从 60 往下拖，衣服就出来了。
//
//  运行：esc 退出
// ============================================================
#include <opencv2/opencv.hpp>
#include <iostream>

using namespace cv;
using namespace std;

// 滑块默认值（可被拖动修改）
int H_min = 0,   H_max = 20;
int S_min = 60,  V_min = 60;

Mat frame, hsv, mask, result;

// 滑块回调：每次拖动都会重新算一遍
void on_trackbar(int, void*) {
    // 双段阈值抓红
    Mat mask1, mask2;
    inRange(hsv, Scalar(H_min, S_min, V_min), Scalar(H_max, 255, 255), mask1);   // 低段红
    inRange(hsv, Scalar(170,  S_min, V_min), Scalar(180, 255, 255), mask2);      // 高段红
    mask = mask1 | mask2;

    // 找轮廓
    result = frame.clone();
    vector<vector<Point>> contours;
    findContours(mask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    for (size_t i = 0; i < contours.size(); i++) {
        double area = contourArea(contours[i]);
        if (area < 100) continue;   // 过滤小噪点
        Rect r = boundingRect(contours[i]);

        // 窄长条（高 > 宽）-> 蓝框，可能是灯条
        if (r.height > r.width * 1.5) {
            rectangle(result, r, Scalar(255, 0, 0), 2);   // 蓝 = 灯条候选
        }
        // 大块红 -> 绿框
        else {
            rectangle(result, r, Scalar(0, 255, 0), 2);   // 绿 = 大块红色物体
        }
    }

    // 在画面左上角显示当前阈值，方便对照
    char buf[128];
    snprintf(buf, sizeof(buf), "H[%d-%d] S>=%d V>=%d", H_min, H_max, S_min, V_min);
    putText(result, buf, Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 255, 255), 2);

    imshow("Tune", result);
    imshow("Mask", mask);
}

int main() {
    VideoCapture cap(0);
    if (!cap.isOpened()) {
        cout << "[ERROR] Cannot open camera" << endl;
        return -1;
    }
    cout << "Drag the sliders to tune HSV thresholds. Press ESC to quit." << endl;

    namedWindow("Tune", WINDOW_AUTOSIZE);
    createTrackbar("H_min", "Tune", &H_min, 180, on_trackbar);
    createTrackbar("H_max", "Tune", &H_max, 180, on_trackbar);
    createTrackbar("S_min", "Tune", &S_min, 255, on_trackbar);
    createTrackbar("V_min", "Tune", &V_min, 255, on_trackbar);

    while (true) {
        cap >> frame;
        if (frame.empty()) break;

        cvtColor(frame, hsv, COLOR_BGR2HSV);

        on_trackbar(0, 0);   // 每帧重算

        if (waitKey(30) == 27) break;   // ESC
    }

    destroyAllWindows();
    return 0;
}
