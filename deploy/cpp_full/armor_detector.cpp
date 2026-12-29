// ============================================================
// armor_detector.cpp —— YOLO 装甲板检测模块（实现）
//
// 复用 day_cpp_detect.cpp 里已验证的输出格式解析：
//   输出 shape = (1, 18, 8400)
//   18 个特征 = 4(框 cx,cy,w,h) + 2(类别 blue,red) + 12(4角点×3: x,y,visible)
//   [0]=cx, [1]=cy, [2]=w, [3]=h
//   [4]=blue分数, [5]=red分数
//   [6~17]=4角点 (x, y, visible)，每角点占 3 位
// ============================================================
#include "armor_detector.h"

namespace armor {

ArmorDetector::ArmorDetector(const std::string& modelPath,
                             int inputWidth, int inputHeight)
    : inputWidth_(inputWidth), inputHeight_(inputHeight),
      confThreshold_(0.5f), nmsThreshold_(0.45f) {
    net_ = cv::dnn::readNetFromONNX(modelPath);
    if (net_.empty()) {
        throw std::runtime_error("加载模型失败: " + modelPath);
    }
}

cv::Mat ArmorDetector::preprocess(const cv::Mat& frame,
                                  float& scale, float& padW, float& padH) {
    int origW = frame.cols, origH = frame.rows;

    // letterbox：等比缩放，取宽高里较小的缩放比
    scale = std::min((float)inputWidth_ / origW, (float)inputHeight_ / origH);
    int newW = (int)std::round(origW * scale);
    int newH = (int)std::round(origH * scale);
    padW = (inputWidth_ - newW) / 2.0f;
    padH = (inputHeight_ - newH) / 2.0f;

    // 缩放
    cv::Mat resized;
    cv::resize(frame, resized, cv::Size(newW, newH), 0, 0, cv::INTER_LINEAR);

    // padding（灰色 114，和训练一致）
    cv::Mat padded;
    cv::copyMakeBorder(resized, padded,
                       (int)padH, (int)(inputHeight_ - newH - padH),
                       (int)padW, (int)(inputWidth_ - newW - padW),
                       cv::BORDER_CONSTANT, cv::Scalar(114, 114, 114));

    // 转 blob：归一化 ÷255，BGR→RGB
    cv::Mat blob = cv::dnn::blobFromImage(
        padded, 1.0 / 255.0, cv::Size(inputWidth_, inputHeight_),
        cv::Scalar(), true, false);
    return blob;
}

std::vector<Detection> ArmorDetector::detect(const cv::Mat& frame) {
    std::vector<Detection> detections;

    // 1. 预处理
    float scale, padW, padH;
    cv::Mat blob = preprocess(frame, scale, padW, padH);
    net_.setInput(blob);

    // 2. 推理
    std::vector<cv::Mat> outputs;
    net_.forward(outputs, net_.getUnconnectedOutLayersNames());
    if (outputs.empty()) return detections;

    cv::Mat output = outputs[0];              // (1, 18, 8400)
    const int numCandidate = output.size[2];  // 8400
    const int numFeatures  = output.size[1];  // 18
    float* data = (float*)output.data;

    // 3. 解析输出
    std::vector<cv::Rect> boxes;
    std::vector<float> confidences;
    std::vector<int> classIds;
    std::vector<std::vector<cv::Point2f>> cornersList;

    for (int i = 0; i < numCandidate; i++) {
        // 类别分数：[4]=blue, [5]=red
        float blueScore = data[4 * numCandidate + i];
        float redScore  = data[5 * numCandidate + i];
        int classId = (redScore > blueScore) ? 1 : 0;
        float score = std::max(blueScore, redScore);

        if (score < confThreshold_) continue;

        // 框：[0]=cx, [1]=cy, [2]=w, [3]=h
        float cx = data[0 * numCandidate + i];
        float cy = data[1 * numCandidate + i];
        float w  = data[2 * numCandidate + i];
        float h  = data[3 * numCandidate + i];
        float left = cx - w / 2.0f;
        float top  = cy - h / 2.0f;
        cv::Rect box((int)left, (int)top, (int)w, (int)h);

        // 4 个角点：[6~17]，每角点 (x, y, visible)
        std::vector<cv::Point2f> corners;
        for (int k = 0; k < 4; k++) {
            float kx = data[(6 + k * 3 + 0) * numCandidate + i];
            float ky = data[(6 + k * 3 + 1) * numCandidate + i];
            corners.push_back(cv::Point2f(kx, ky));
        }

        boxes.push_back(box);
        confidences.push_back(score);
        classIds.push_back(classId);
        cornersList.push_back(corners);
    }

    // 4. NMS 去重
    std::vector<int> indices;
    cv::dnn::NMSBoxes(boxes, confidences, confThreshold_, nmsThreshold_, indices);

    // 5. 坐标映射回原图 + 组装结果
    static const std::string names[2] = { "blue", "red" };
    for (int idx : indices) {
        Detection d;
        // 框：去掉 padding，除以缩放比
        d.box = cv::Rect(
            (int)std::round((boxes[idx].x - padW) / scale),
            (int)std::round((boxes[idx].y - padH) / scale),
            (int)std::round(boxes[idx].width  / scale),
            (int)std::round(boxes[idx].height / scale));

        // 角点：同样映射回原图
        for (const cv::Point2f& kp : cornersList[idx]) {
            float kx = (kp.x - padW) / scale;
            float ky = (kp.y - padH) / scale;
            d.corners.push_back(cv::Point2f(kx, ky));
        }

        d.classId = classIds[idx];
        d.confidence = confidences[idx];
        d.className = names[d.classId];
        detections.push_back(d);
    }

    return detections;
}

} // namespace armor
