// ============================================================
//  Homework 5: resize image to 300x300, then flip horizontal & vertical,
//  show and save the flipped images.
// ============================================================
#include <opencv2/opencv.hpp>
#include <iostream>

using namespace cv;
using namespace std;

int main() {
    // 1. Read image
    string imagePath = "assets/frame_50.png";
    Mat src = imread(imagePath);
    if (src.empty()) {
        cout << "[ERROR] Cannot read image: " << imagePath << endl;
        return -1;
    }
    cout << "Image loaded: " << imagePath << "  size " << src.cols << "x" << src.rows << endl;

    // 2. Resize to 300x300 (ignore original aspect ratio)
    Mat resized;
    resize(src, resized, Size(300, 300));
    cout << "Resized to: " << resized.cols << "x" << resized.rows << endl;

    // 3. Horizontal flip (mirror) and vertical flip (upside down)
    Mat flip_h, flip_v;
    flip(resized, flip_h, 1);   // 1 = horizontal flip
    flip(resized, flip_v, 0);   // 0 = vertical flip

    // 4. Save to local files
    imwrite("flip_h.jpg", flip_h);
    imwrite("flip_v.jpg", flip_v);
    cout << "Saved: flip_h.jpg (horizontal) and flip_v.jpg (vertical)" << endl;

    // 5. Show three windows: resized / horizontal flip / vertical flip
    imshow("resized 300x300", resized);
    imshow("flip_h (horizontal)", flip_h);
    imshow("flip_v (vertical)", flip_v);

    cout << "\nPress any key to close all windows..." << endl;
    waitKey(0);                 // press any key to close
    destroyAllWindows();
    return 0;
}
