# -*- coding: utf-8 -*-
"""
ArmorVision - PnP 测距模块（Python 验证版）

工程化写法：把 PnP 测距拆成清晰的几个函数，方便：
  1. 逻辑验证（本文件现在做的）
  2. 以后换成真实相机内参 + 真实检测框直接复用

整条逻辑链（对应你吃透的原理）：
    标定阶段：已知距离 -> 反推焦距 f   （相似三角形正着用）
    解算阶段：已知焦距 -> 反推距离 d   （相似三角形倒着用，就是本文件）

本文件做的是「解算阶段」，分四步：
    1. 加载相机内参 K（真实标定后填 config/camera.yaml，现在先用模拟值）
    2. 给定装甲板 4 个角点的 3D 坐标（真实尺寸 125mm x 55mm）
    3. 用投影公式把 3D 拍到 2D（模拟相机"看到"什么）
    4. 用 cv2.solvePnP 从 2D 反推 3D 位置，对比误差
"""

import cv2
import numpy as np


# ============================================================
# 第 1 步：相机内参 K
# ============================================================
# 真实标定后，把下面 4 个数换成标定结果（写入 config/camera.yaml 再读也行）。
# 现在先用「模拟内参」验证逻辑：
#   分辨率 640x480，焦距 600 像素，光心在正中心。
def load_camera_intrinsics():
    """返回内参矩阵 K（3x3）和畸变系数。

    真实项目里这里应该改成：从 config/camera.yaml 读取标定结果。
    """
    fx, fy = 600.0, 600.0      # 焦距（像素）
    cx, cy = 320.0, 240.0      # 光心（像素）
    K = np.array([
        [fx, 0,  cx],
        [0,  fy, cy],
        [0,  0,  1 ],
    ], dtype=np.float64)
    dist = None                # 无畸变
    return K, dist


# ============================================================
# 第 2 步：装甲板 3D 角点（真实尺寸）
# ============================================================
# RoboMaster 大装甲板：宽 125mm，高 55mm。
# 4 个角点，坐标系原点取板子中心，顺序：左上、右上、右下、左下（逆时针）。
def build_armor_points_3d(width_mm=125.0, height_mm=55.0):
    """返回装甲板 4 个角点的 3D 坐标（单位：毫米）。"""
    half_w, half_h = width_mm / 2.0, height_mm / 2.0
    pts = np.array([
        [-half_w, -half_h, 0.0],   # 左上
        [ half_w, -half_h, 0.0],   # 右上
        [ half_w,  half_h, 0.0],   # 右下
        [-half_w,  half_h, 0.0],   # 左下
    ], dtype=np.float64)
    return pts


# ============================================================
# 第 3 步：投影 3D -> 2D（模拟相机看到什么）
# ============================================================
# 投影公式（相似三角形正着用）：
#     u = fx * (X / Z) + cx
#     v = fy * (Y / Z) + cy
# 这里 Z 是「相机坐标系下的 Z」。我们把板子从自身坐标系平移过去：
#     Xc = X + tx,  Yc = Y + ty,  Zc = tz
def project_points(points_3d, K, tx, ty, tz):
    """把 3D 点投影到 2D 像素坐标。

    参数 tx/ty/tz 是板子中心相对相机的位置（毫米），tz 就是距离。
    """
    fx, fy = K[0, 0], K[1, 1]
    cx, cy = K[0, 2], K[1, 2]
    pts_2d = []
    for (x, y, z) in points_3d:
        Xc = x + tx
        Yc = y + ty
        Zc = tz
        u = fx * (Xc / Zc) + cx
        v = fy * (Yc / Zc) + cy
        pts_2d.append([u, v])
    return np.array(pts_2d, dtype=np.float64)


# ============================================================
# 第 4 步：solvePnP 从 2D 反推 3D（比赛时真正做的）
# ============================================================
def solve_pnp(points_3d, points_2d, K, dist=None):
    """从 2D 角点反推板子相对相机的位姿，返回 (rvec, tvec)。

    tvec[2] 就是距离 d。
    """
    success, rvec, tvec = cv2.solvePnP(points_3d, points_2d, K, dist)
    return rvec, tvec


# ============================================================
# 主流程：设一个"真实答案"，反推后对比
# ============================================================
def main():
    K, dist = load_camera_intrinsics()
    armor_3d = build_armor_points_3d(125.0, 55.0)

    # ---- 这里是你可以改的「真实答案」 ----
    TRUE_Z = 1500.0     # 真实距离（毫米）
    TRUE_TX = 100.0     # 真实水平偏移
    TRUE_TY = -20.0     # 真实垂直偏移
    # --------------------------------------

    print("=" * 56)
    print("ArmorVision - PnP 测距（Python 验证版）")
    print("=" * 56)
    print(f"内参矩阵 K:\n{K}")
    print(f"\n【答案】板子真实放在：Z={TRUE_Z}mm, X={TRUE_TX}mm, Y={TRUE_TY}mm")

    # 正着投影：3D -> 2D
    pts_2d = project_points(armor_3d, K, TRUE_TX, TRUE_TY, TRUE_Z)
    print(f"\n相机『看到』的 2D 角点（像素）:\n{np.round(pts_2d, 2)}")
    # 算一下板子在图上的像素宽度（验证相似三角形）
    pixel_w = pts_2d[1, 0] - pts_2d[0, 0]
    print(f"  -> 图上像素宽度 ≈ {pixel_w:.1f} px（相似三角形：f*W/Z = {K[0,0]*125.0/TRUE_Z:.1f} px）")

    # 倒着解：solvePnP 反推
    rvec, tvec = solve_pnp(armor_3d, pts_2d, K, dist)
    est_x, est_y, est_z = tvec.ravel()

    print("\n" + "=" * 56)
    print("【验收】反推 vs 真实")
    print("=" * 56)
    print(f"  距离 Z : 真实 {TRUE_Z:8.1f} mm  vs  反推 {est_z:8.1f} mm   误差 {abs(est_z-TRUE_Z):.4f} mm")
    print(f"  水平 X : 真实 {TRUE_TX:8.1f} mm  vs  反推 {est_x:8.1f} mm   误差 {abs(est_x-TRUE_TX):.4f} mm")
    print(f"  垂直 Y : 真实 {TRUE_TY:8.1f} mm  vs  反推 {est_y:8.1f} mm   误差 {abs(est_y-TRUE_TY):.4f} mm")

    # 旋转矩阵（正对时应接近单位阵）
    R, _ = cv2.Rodrigues(rvec)
    print(f"\n旋转矩阵 R（正对时应接近单位阵）:\n{np.round(R, 3)}")

    print("\n思考：把 TRUE_Z 改成 3000，图上像素宽度会怎么变？反推还准吗？")


if __name__ == "__main__":
    main()
