// ============================================================
//  Homework 6: read from camera (webcam) and show live video.
//  Press ESC (27) to quit.
// ============================================================
#include <opencv2/opencv.hpp>
#include <iostream>

using namespace cv;
using namespace std;

int main() {
    // 0 = default camera (built-in webcam)
    VideoCapture cap(0);
    if (!cap.isOpened()) {
        cout << "[ERROR] Cannot open camera." << endl;
        cout << "Try changing 0 to 1 in: VideoCapture cap(0)" << endl;
        return -1;
    }

    cout << "Camera opened. Press ESC to quit." << endl;

    Mat frame;
    while (true) {
        cap >> frame;                 // grab one frame
        if (frame.empty()) {
            cout << "[ERROR] Empty frame." << endl;
            break;
        }

        imshow("Camera (homework6)", frame);

        // wait 30ms; press ESC (key 27) to exit
        if (waitKey(30) == 27) break;
    }

    cap.release();
    destroyAllWindows();
    return 0;
}
