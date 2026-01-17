#coding:utf-8
from ultralytics import YOLO
import torch
# 加载预训练模型
model = YOLO("yolov8n.pt")
# Use the model
if __name__ == '__main__':
    results = model.train(
    data='./datasets_bk/data.yaml', 
    epochs=100, 
    batch=4,  # 最小批大小
    device='cuda',
    patience=15
)
    # Use the model
    # results = model.train(data='datasets_bk/data.yaml', epochs=100, batch=4, device='cuda') # 训练模型
    # torch.set_num_threads(14)
    # results = model.train(data='datasets_bk/data.yaml', epochs=100, batch=8,  # 增大批大小
    # workers=8  # 多线程数据加载
    # )  # 训练模型
    # 将模型转为onnx格式
    # success = model.export(format='onnx')



# # coding:utf-8
# import torch
# from ultralytics import YOLO

# # 检查GPU是否可用
# print(f"CUDA available: {torch.cuda.is_available()}")
# print(f"GPU count: {torch.cuda.device_count()}")
# if torch.cuda.is_available():
#     print(f"Current GPU: {torch.cuda.get_device_name(0)}")

# # 加载预训练模型
# model = YOLO("yolov8n.pt")

# if __name__ == '__main__':
#     # 训练模型 - 添加GPU配置和其他优化参数
#     results = model.train(
#         data='datasets_bk/data.yaml',
#         epochs=100,
#         batch=4,
#         device=0,  # 使用第一个GPU，如果有多个GPU可以用[0,1,2,3]
#         # device='cpu',  # 如果要强制使用CPU，取消注释这行
#         workers=4,  # 数据加载线程数
#         cache=True,  # 缓存数据集到内存以加速训练
#         amp=True,  # 启用混合精度训练（减少显存占用，加速训练）
#         project='runs/train',  # 项目文件夹
#         name='yolov8_gpu_train',  # 实验名称
#         save_period=10,  # 每10个epoch保存一次模型
#         patience=20,  # 早停机制
#         optimizer='SGD',  # 优化器选择
#         lr0=0.01,  # 初始学习率
#         momentum=0.937,  # SGD动量
#         weight_decay=0.0005,  # 权重衰减
#         warmup_epochs=3,  # 预热epoch数
#         warmup_momentum=0.8,  # 预热动量
#         warmup_bias_lr=0.1,  # 预热偏置学习率
#         box=7.5,  # box损失权重
#         cls=0.5,  # 分类损失权重
#         dfl=1.5,  # DFL损失权重
#         hsv_h=0.015,  # 图像HSV-Hue增强
#         hsv_s=0.7,  # 图像HSV-Saturation增强
#         hsv_v=0.4,  # 图像HSV-Value增强
#         degrees=0.0,  # 图像旋转
#         translate=0.1,  # 图像平移
#         scale=0.5,  # 图像缩放
#         shear=0.0,  # 图像剪切
#         perspective=0.0,  # 图像透视变换
#         flipud=0.0,  # 图像上下翻转概率
#         fliplr=0.5,  # 图像左右翻转概率
#         mosaic=1.0,  # 图像马赛克增强概率
#         mixup=0.0,  # 图像mixup增强概率
#         copy_paste=0.0,  # 分割copy-paste增强概率
#         verbose=True,  # 详细输出
#         seed=0,  # 随机种子
#         deterministic=True,  # 确保结果可重现
#         single_cls=False,  # 单类训练
#         rect=False,  # 矩形训练
#         cos_lr=False,  # 余弦学习率调度
#         close_mosaic=10,  # 最后几个epoch关闭马赛克增强
#         resume=False,  # 恢复训练
#         fraction=1.0,  # 使用数据集的比例
#         plots=True,  # 保存训练图表
#         # 如果显存不足，可以调整以下参数
#         # batch=2,  # 减少batch size
#         # imgsz=416,  # 减少图像尺寸
#     )
    
#     # 训练完成后的模型验证
#     print("\n=== 训练完成，开始验证 ===")
#     val_results = model.val()
#     print(f"验证结果: {val_results}")
    
#     # 将模型转为onnx格式
#     print("\n=== 导出ONNX模型 ===")
#     try:
#         success = model.export(format='onnx', device=0)  # 在GPU上导出
#         print(f"ONNX导出成功: {success}")
#     except Exception as e:
#         print(f"ONNX导出失败: {e}")
        
#     # 显示训练统计信息
#     print("\n=== 训练统计 ===")
#     if torch.cuda.is_available():
#         print(f"GPU显存使用: {torch.cuda.memory_allocated(0)/1024**3:.2f} GB")
#         print(f"GPU显存缓存: {torch.cuda.memory_reserved(0)/1024**3:.2f} GB")
        
#     print("训练完成！")