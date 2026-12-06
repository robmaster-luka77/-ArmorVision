// ============================================================
//  视觉组通识 - 基础图像处理：三种滤波去噪对比（C++ 版）
//
//  功能：造一张带噪点的图 -> 分别做均值/高斯/中值滤波 -> 对比效果
//
//  对应知识点（图像预处理 -> 空域滤波/去噪）：
//     均值滤波  cv::blur()        窗口直接求平均（边缘会糊）
//     高斯滤波  cv::GaussianBlur() 加权平均，近的重远的轻（最常用）
//     中值滤波  cv::medianBlur()   排序取中间值（保边缘、专治椒盐噪声）
//
//  编译运行后，会生成并显示 4 张图：
//     src（原图带噪点）-> blur / gaussian / median 三种结果
// ============================================================

#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>

using namespace std;
using namespace cv;

// ---------- 可调参数 ----------
const int   IMG_W = 400;          // 造图宽度
const int   IMG_H = 300;          // 造图高度
const int   KERNEL = 5;           // 滤波窗口大小（越大去噪越狠，也越糊）

int main() {
    // 第 1 步：造一张「纯色背景 + 一个白色方块」的干净图
    //          这样能清楚看到滤波对「边缘」的影响
    Mat src(IMG_H, IMG_W, CV_8UC1, Scalar(40));   // 深灰背景
    rectangle(src, Rect(120, 90, 160, 120), Scalar(220), FILLED);  // 白色方块

    // 第 2 步：往图里撒「椒盐噪声」（黑白随机杂点）
    Mat noisy = src.clone();
    RNG rng(12345);                              // 固定随机种子，保证结果可复现
    int noiseCount = IMG_W * IMG_H * 3 / 100;    // 3% 的像素是噪点
    for (int i = 0; i < noiseCount; i++) {
        int x = rng.uniform(0, IMG_W);
        int y = rng.uniform(0, IMG_H);
        noisy.at<uchar>(y, x) = (rng.uniform(0, 2) == 0) ? 0 : 255;  // 随机黑或白
    }

    // 第 3 步：三种滤波
    Mat blurImg, gaussImg, medianImg;
    blur(noisy, blurImg, Size(KERNEL, KERNEL));                          // 均值
    GaussianBlur(noisy, gaussImg, Size(KERNEL, KERNEL), 0);              // 高斯
    medianBlur(noisy, medianImg, KERNEL);                                 // 中值

    // 第 4 步：打印说明 + 显示结果
    cout << "========== 三种滤波去噪对比 ==========" << endl;
    cout << "窗口大小 KERNEL = " << KERNEL << endl;
    cout << "噪点数量 = " << noiseCount << " (3%)" << endl;
    cout << endl;
    cout << "观察要点：" << endl;
    cout << "  1. 中值滤波 -> 噪点去得最干净，且白色方块边缘最清晰" << endl;
    cout << "  2. 均值/高斯 -> 噪点去了，但方块边缘被模糊（尤其均值）" << endl;
    cout << "  3. 这解释了为什么「中值滤波能保边缘」" << endl;

    // 保存四张图，方便你放大对比
    imwrite("filter_src.jpg",    noisy);
    imwrite("filter_blur.jpg",   blurImg);
    imwrite("filter_gauss.jpg",  gaussImg);
    imwrite("filter_median.jpg", medianImg);
    cout << endl << "[OK] 已保存 4 张结果图：filter_src / blur / gauss / median .jpg" << endl;

    // 弹窗显示（有 GUI 时）
    namedWindow("src", WINDOW_NORMAL);
    namedWindow("blur", WINDOW_NORMAL);
    namedWindow("gaussian", WINDOW_NORMAL);
    namedWindow("median", WINDOW_NORMAL);
    imshow("src", noisy);
    imshow("blur", blurImg);
    imshow("gaussian", gaussImg);
    imshow("median", medianImg);

    cout << "按任意键关闭窗口..." << endl;
    waitKey(0);
    destroyAllWindows();

    return 0;
}
