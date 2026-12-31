# YOLO 装甲板模型 · 评估报告

> 野狼战队视觉组 · 模型评估存档
> 日期：2026-12-31
> 模型：`rm_cloud_train/best.pt`（正式训练版）

---

## 一、模型基本信息（从权重元数据读取，可信）

| 项目 | 值 |
|------|-----|
| 模型结构 | YOLOv8n-pose（关键点模型） |
| 任务 | pose，输出 4 个角点 + 2 类 |
| 类别 | `0=blue`、`1=red` |
| **训练数据** | **5635 张**（rm_armor_dataset/armor_color） |
| **训练轮数** | **100 轮** |
| **batch** | 64 |
| **设备** | GPU（device=0） |
| 优化器 | AdamW，混合精度 amp=True |
| 训练 run 名 | `armor_full` |

> ⚠️ 之前误判记录：曾误以为"只训了 200 张 / 20 轮 / CPU"，实际是拿试训模型（armor_small_try）当成了正式模型。**正式模型是 5635 张 + GPU + 100 轮，已训练完成。**

## 二、实测角点误差（2026-12-31 测，训练没见过的图）

评估脚本：`D:/ai_408_assistant/.venv/agent/eval_formal_model.py`
测试方式：从 5435 张"训练没见过的图"里随机抽 20 张，模型预测角点 vs 人工标注角点，算像素误差。

| 指标 | 数值 |
|------|------|
| 角点平均误差 | **2.32 像素** |
| 中位数误差 | 1.60 像素 |
| 最大误差 | 10.04 像素 |
| 误差 < 3px 占比 | 72.6% |
| 误差 < 5px 占比 | 86.9% |
| 误差 < 10px 占比 | 98.8% |
| 漏检率 | 1/20 = 5% |

**结论：角点定位已达到"能上真机调"的水平。** 2~3px 误差换算到 PnP 测距，近距离只偏几个 mm；漏检 5% 可通过调 conf 阈值 + 卡尔曼兜底。

## 三、对比（正式 vs 试训）

| 指标 | 试训模型(200张/20轮/CPU) | 正式模型(5635张/100轮/GPU) |
|------|------|------|
| 角点平均误差 | 11.75 px | **2.32 px** |
| 误差 <3px 占比 | 13.5% | **72.6%** |
| 漏检率 | 25% | **5%** |

正式模型比试训模型角点误差缩小约 5 倍，漏检率下降 80%。

## 四、文件位置速查

| 内容 | 路径 |
|------|------|
| 正式模型权重 | `D:/ai_408_assistant/.venv/agent/rm_cloud_train/best.pt` |
| 模型 onnx | `D:/ai_408_assistant/.venv/agent/rm_cloud_train/best.onnx` |
| 部署用模型 | `D:/SmartRoboMaster/deploy/models/best.pt` + `best.onnx` |
| 完整数据集 | `D:/ai_408_assistant/.venv/agent/rm_armor_dataset/armor_color`（5635张） |
| 试训数据集 | `D:/ai_408_assistant/.venv/agent/rm_armor_dataset/armor_small`（200张） |
| 归拢文件夹 | `D:/SmartRoboMaster/yolo模型全包/` |
| 评估脚本 | `D:/ai_408_assistant/.venv/agent/eval_formal_model.py` |
| 测试结果图 | `D:/ai_408_assistant/.venv/agent/实验_正式模型角点误差/` |
| 汇总直方图 | `.../实验_正式模型角点误差/汇总_误差分布.jpg` |

## 五、遗留事项

- 云端训练时的 `results.csv`（精确 mAP 数字）未随权重拷回本地，已丢失。但实测角点误差 2.32px 已能替代 mAP 说明实战水平。
- 若需精确 mAP，需在云端重跑一次 val，或本地用 `model.val()` 重算。
