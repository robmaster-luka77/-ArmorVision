# -*- coding: utf-8 -*-
"""
SmartRoboMaster - YOLO 模型实时检测测试脚本（回顾 + 跑通）

用途：
  1. 验证 best.pt（pose 模型）能正常加载、实时检测装甲板
  2. 在画面上实时显示：检测框 + 类别 + 置信度 + 4 个角点

运行：
  用训练时的 Python 环境（D:/ai_408_assistant/.venv）执行：
      python yolo_test.py

按键：
  ESC 退出

说明：
  best.pt 是 pose（关键点检测）模型，输出「框 + 4 个角点」。
  这 4 个角点，后面可以直接喂给 solvePnP 做测距。
"""
import cv2
from ultralytics import YOLO

MODEL_PATH = "D:/SmartRoboMaster/deploy/models/best.pt"


def main():
    model = YOLO(MODEL_PATH)
    print("模型加载成功:", MODEL_PATH)
    print("任务类型:", model.task, "| 类别:", model.names)

    cap = cv2.VideoCapture(0)
    if not cap.isOpened():
        print("[ERROR] 摄像头打开失败")
        return

    print("实时检测中... 按 ESC 退出")

    while True:
        ret, frame = cap.read()
        if not ret:
            break

        # 推理（conf 调低一点，先看能不能框到）
        results = model.predict(frame, conf=0.9, verbose=False)

        # 可视化：框 + 类别 + 置信度 + 关键点
        annotated = results[0].plot()

        cv2.imshow("SmartRoboMaster - YOLO test", annotated)

        if cv2.waitKey(1) & 0xFF == 27:  # ESC
            break

    cap.release()
    cv2.destroyAllWindows()


if __name__ == "__main__":
    main()
