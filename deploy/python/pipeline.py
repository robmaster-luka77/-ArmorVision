# -*- coding: utf-8 -*-
"""
SmartRoboMaster - pipeline.py  全流程闭环（路 A 第 1 步）

整条链（YOLO -> 角点 -> PnP -> 显示距离）：
    摄像头读帧
      -> YOLO pose 推理：得到「框 + 4 个角点 + 类别 + 置信度」
      -> 直接用 4 个角点做 PnP（pose 模型优势：跳过抠灯条）
      -> solvePnP 算出距离（tvec 的 Z）
      -> 在画面里画框、画角点、写「距离 XX 米」

运行：
    用训练时的 Python 环境（D:/ai_408_assistant/.venv）：
        python pipeline.py

按键：
    ESC 退出

说明：
    1. 相机内参目前是「模拟值」（600/600/320/240），真实标定后要替换。
    2. 装甲板尺寸目前是「明信片实测值」（28mm x 26mm），上真机后换成标准尺寸。
    3. 这两个参数不准，距离就只是一个「相对参考」，等标定+真实尺寸后才会准。
"""

import cv2
import numpy as np
from ultralytics import YOLO

from pnp_solver import load_camera_intrinsics, build_armor_points_3d, solve_pnp

# ---------- 配置区（以后要改的都集中在这里） ----------
MODEL_PATH = "D:/SmartRoboMaster/deploy/models/best.pt"

# 相机内参（模拟值占位，标定后替换）
# 注意：图像分辨率决定 cx,cy 应为宽高的一半。先用 640x480 假设。
CAM_FX, CAM_FY = 600.0, 600.0
CAM_CX, CAM_CY = 320.0, 240.0

# 装甲板真实尺寸（明信片实测，单位毫米）
ARMOR_W_MM = 28.0   # 宽（左右）
ARMOR_H_MM = 26.0   # 高（上下）

CONF = 0.5          # 置信度门槛
CAMERA_ID = 0       # 摄像头编号
# -------------------------------------------------------


def main():
    # 1. 加载模型
    model = YOLO(MODEL_PATH)
    print("模型加载成功:", model.task, "| 类别:", model.names)

    # 2. 准备相机内参 + 装甲板 3D 角点
    K = np.array([
        [CAM_FX, 0, CAM_CX],
        [0, CAM_FY, CAM_CY],
        [0, 0, 1],
    ], dtype=np.float64)
    armor_3d = build_armor_points_3d(ARMOR_W_MM, ARMOR_H_MM)
    print(f"内参 K 中心: ({CAM_CX}, {CAM_CY}) | 装甲板尺寸: {ARMOR_W_MM}mm x {ARMOR_H_MM}mm")

    # 3. 打开摄像头
    cap = cv2.VideoCapture(CAMERA_ID)
    if not cap.isOpened():
        print("[ERROR] 摄像头打开失败，检查摄像头是否被占用")
        return

    print("实时测距中... 按 ESC 退出")
    print("提示：把明信片装甲板正对摄像头，画面里会显示距离。")

    while True:
        ret, frame = cap.read()
        if not ret:
            break

        # 4. YOLO 推理
        results = model.predict(frame, conf=CONF, verbose=False)
        r = results[0]

        # 5. 遍历每个检测到的目标
        if r.boxes is not None and len(r.boxes) > 0:
            boxes = r.boxes.xyxy.cpu().numpy()      # 框 [x1,y1,x2,y2]
            confs = r.boxes.conf.cpu().numpy()      # 置信度
            clss = r.boxes.cls.cpu().numpy()        # 类别 id

            # pose 模型的关键点：shape = (N, K, 2)，K 是关键点数（本模型 4 个角点）
            kpts = None
            if r.keypoints is not None and r.keypoints.xy is not None:
                kpts = r.keypoints.xy.cpu().numpy()

            for i in range(len(boxes)):
                x1, y1, x2, y2 = boxes[i]
                conf = confs[i]
                cls_id = int(clss[i])
                label = model.names.get(cls_id, str(cls_id))

                # 画框
                cv2.rectangle(frame, (int(x1), int(y1)), (int(x2), int(y2)), (0, 255, 0), 2)

                # 取 4 个角点（2D 像素坐标）
                distance = None
                if kpts is not None and i < len(kpts):
                    pts2d = kpts[i]  # shape (4, 2)
                    # 画角点
                    for (px, py) in pts2d:
                        cv2.circle(frame, (int(px), int(py)), 4, (0, 0, 255), -1)

                    # 6. PnP 测距（角点数要 >= 4）
                    if len(pts2d) >= 4:
                        # 关键：solvePnP 对点的形状/类型很挑，
                        # 必须转成 float64 且 shape (4,1,2) 的标准格式。
                        pts2d_cv = np.asarray(pts2d, dtype=np.float64).reshape(-1, 1, 2)
                        rvec, tvec = solve_pnp(armor_3d, pts2d_cv, K, dist=None)
                        t = tvec.ravel()
                        distance = t[2]  # Z 就是距离，单位 mm

                # 7. 在框上方写标签 + 距离
                text = f"{label} {conf:.2f}"
                if distance is not None:
                    text += f"  {distance/1000:.2f}m"
                cv2.putText(frame, text, (int(x1), int(y1) - 8),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 255, 0), 2)

        # 左上角显示 FPS
        cv2.imshow("SmartRoboMaster - pipeline", frame)

        if cv2.waitKey(1) & 0xFF == 27:  # ESC
            break

    cap.release()
    cv2.destroyAllWindows()


if __name__ == "__main__":
    main()
