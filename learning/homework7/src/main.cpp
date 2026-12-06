// ============================================================
//  Homework 7:
//   1) convert BGR color image to grayscale and show it
//   2) split B, G, R channels and show each one (3 grayscale images)
// ============================================================
#include <opencv2/opencv.hpp>
#include <iostream>

using namespace cv;
using namespace std;

int main() {
    // 1. Read color image
    string imagePath = "assets/frame_50.png";
    Mat src = imread(imagePath);
    if (src.empty()) {
        cout << "[ERROR] Cannot read image: " << imagePath << endl;
        return -1;
    }
    cout << "Image loaded: " << imagePath << "  size " << src.cols << "x" << src.rows << endl;

    // 2. Convert BGR -> grayscale
    Mat gray;
    cvtColor(src, gray, COLOR_BGR2GRAY);
    imshow("Gray", gray);
    imwrite("gray.jpg", gray);

    // 3. Split B, G, R channels
    vector<Mat> channels;   // channels[0]=B, channels[1]=G, channels[2]=R
    split(src, channels);

    imshow("Channel B (blue)", channels[0]);
    imshow("Channel G (green)", channels[1]);
    imshow("Channel R (red)", channels[2]);

    imwrite("channel_b.jpg", channels[0]);
    imwrite("channel_g.jpg", channels[1]);
    imwrite("channel_r.jpg", channels[2]);

    cout << "Saved: gray.jpg, channel_b.jpg, channel_g.jpg, channel_r.jpg" << endl;
    cout << "\nPress any key to close all windows..." << endl;

    waitKey(0);
    destroyAllWindows();
    return 0;
}
