// ============================================================
//  vision_review.cpp  —— 视觉复习：颜色提取 + 轮廓提取
//
//  目标（对应学习计划 A1-1 前两部分）：
//    第①部分：HSV 颜色空间 + inRange 抠出红色灯条 + 形态学去噪
//    第②部分：findContours 找轮廓 + 过滤 + 画框
//
//  运行方式：在 VS Code 终端敲  build_review  （或双击 编译复习实验.bat）
//
//  【你可以自己改的参数，都集中在代码开头的「可调参数区」】
//    - 红色 HSV 阈值（观察：红色在 H 上是"两端"的，所以用双段掩膜）
//    - 形态学核大小（腐蚀/膨胀）
//    - 轮廓过滤条件（面积、长宽比，用来排除地面红色倒影）
// ============================================================

#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <string>

using namespace cv;
using namespace std;

int main()
{
    // ================= 可调参数区（改这里！） =================
    string imagePath = "D:/code/ArmorVision/assets/frame_50.png";   // 输入图（绝对路径，编译后运行也能找到）

    // 红色 HSV 双段阈值（红色在 H 色环上首尾相连，所以要两段）
    // H: 0~180, S: 0~255, V: 0~255
    // 本图灯条是「橙红色」：实测 H 集中在 0~20，S≈220，V≈173
    int h_low1  = 0,   s_low1  = 80,  v_low1  = 60;    // 第一段（橙红，放宽 H 到 20）
    int h_high1 = 20,  s_high1 = 255, v_high1 = 255;
    int h_low2  = 170, s_low2  = 80,  v_low2  = 60;    // 第二段（纯红尾部，备用）
    int h_high2 = 180, s_high2 = 255, v_high2 = 255;

    int morphKernelSize = 5;   // 形态学核大小（腐蚀/膨胀的窗口，越大去噪越狠）
    // =========================================================

    // 读图
    Mat src = imread(imagePath, IMREAD_COLOR);
    if (src.empty()) {
        cout << "[ERROR] Cannot read image: " << imagePath << endl;
        cout << "Please check the image path." << endl;
        return -1;
    }
    cout << "Image loaded: " << imagePath << "  size " << src.cols << "x" << src.rows << endl;

    // ---------- 第①部分：HSV 颜色提取 ----------
    Mat hsv;
    cvtColor(src, hsv, COLOR_BGR2HSV);          // BGR -> HSV

    // 红色双段掩膜
    Mat mask1, mask2, mask;
    inRange(hsv, Scalar(h_low1, s_low1, v_low1), Scalar(h_high1, s_high1, v_high1), mask1);
    inRange(hsv, Scalar(h_low2, s_low2, v_low2), Scalar(h_high2, s_high2, v_high2), mask2);
    mask = mask1 | mask2;                        // 两段合并

    // 【可视化实验】分别保存三段掩膜，观察双段阈值各自抓到什么
    imwrite("build/review_mask1.png", mask1);   // 只有第一段 H 0~20（偏橙红）
    imwrite("build/review_mask2.png", mask2);   // 只有第二段 H 170~180（偏紫红）
    imwrite("build/review_mask_merge.png", mask); // 两段合并（最终用这张）

    // 形态学：先闭运算（填小洞），再开运算（去孤立噪点）
    Mat kernel = getStructuringElement(MORPH_RECT, Size(morphKernelSize, morphKernelSize));
    morphologyEx(mask, mask, MORPH_CLOSE, kernel);
    morphologyEx(mask, mask, MORPH_OPEN,  kernel);

    // ---------- 第②部分：轮廓提取 ----------
    vector<vector<Point>> contours;
    vector<Vec4i> hierarchy;
    findContours(mask, contours, hierarchy, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    // 过滤 + 画框
    Mat result = src.clone();
    int count = 0;
    cout << "Found " << contours.size() << " contours" << endl;

    for (size_t i = 0; i < contours.size(); i++) {
        double area = contourArea(contours[i]);
        // ---- 可调过滤条件（改这里！） ----
        double minArea = 50.0;       // 面积下限：太小的是噪点/倒影，灯条虽小但面积>50
        // --------------------------------
        if (area < minArea) continue;

        // 最小外接矩形
        Rect box = boundingRect(contours[i]);
        double ratio = (double)box.width / (double)box.height;

        // 画出来
        rectangle(result, box, Scalar(0, 255, 0), 2);   // 绿色框
        drawContours(result, contours, (int)i, Scalar(0, 0, 255), 1); // 红色轮廓线
        count++;

        cout << "  Target " << count << ": area=" << area
             << "  box=" << box.width << "x" << box.height
             << "  ratio=" << ratio << endl;
    }
    cout << "Kept " << count << " targets after filtering" << endl;

    // ---------- 输出结果图 ----------
    imwrite("build/review_mask.png",  mask);     // 抠出的二值图
    imwrite("build/review_result.png", result);  // 画了框的结果图
    cout << "\nResults saved to build/ :" << endl;
    cout << "  review_mask.png   -- red light bars (binary)" << endl;
    cout << "  review_result.png -- result with boxes" << endl;

    // Show windows
    imshow("src (original)", src);
    imshow("mask (red)", mask);
    imshow("result (contours+boxes)", result);
    waitKey(0);

    return 0;
}
