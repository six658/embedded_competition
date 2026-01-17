import cv2
import torch
import torch.nn.functional as F
from torchvision.transforms import Compose
from depth_anything_v2.dpt import DepthAnythingV2
from depth_anything_v2.util.transform import NormalizeImage, PrepareForNet, Resize
import os
import numpy as np
import matplotlib


# 定义模型配置字典
model_configs = {
    'vits': {'encoder': 'vits', 'features': 64, 'out_channels': [48, 96, 192, 384]},
    'vitb': {'encoder': 'vitb', 'features': 128, 'out_channels': [96, 192, 384, 768]},
    'vitl': {'encoder': 'vitl', 'features': 256, 'out_channels': [256, 512, 1024, 1024]},
    'vitg': {'encoder': 'vitg', 'features': 384, 'out_channels': [1536, 1536, 1536, 1536]}
}

class DepthPredictor:
    def __init__(self, model_path="./models/Depth-Anything/depth_anything_v2_metric_hypersim_vitl.pth", device="cuda"):#TODO:
        """
        初始化深度预测类

        :param model_path: 模型的路径
        :param device: 使用的设备（默认是 "cuda"）
        """
        model_path = os.path.abspath(model_path)
        self.device = device
        self.model = DepthAnythingV2(**model_configs["vitl"], max_depth=10)
        self.model.load_state_dict(torch.load(model_path, map_location=self.device, weights_only=True))
        self.model.to(self.device).eval()

        # 定义图像预处理步骤
        self.transform = Compose(
            [
                Resize(
                    width=518,
                    height=518,
                    resize_target=False,
                    keep_aspect_ratio=True,
                    ensure_multiple_of=14,
                    resize_method="lower_bound",
                    image_interpolation_method=cv2.INTER_CUBIC,
                ),
                NormalizeImage(mean=[0.485, 0.456, 0.406], std=[0.229, 0.224, 0.225]),
                PrepareForNet(),
            ]
        )
        print("深度模型初始化完成！")

    def predict(self, raw_image):
        """
        执行深度估计预测

        :param raw_image: 输入的原始图像（numpy数组）
        :return: 颜色化深度图（numpy数组）和原始深度数据（numpy数组）
        """
        orig_h, orig_w = raw_image.shape[:2]

        # 图像预处理
        input_image = self.transform({"image": raw_image / 255.0})["image"]
        input_image = torch.from_numpy(input_image).unsqueeze(0).cuda()

        # 深度预测
        raw_depth = self.model(input_image)
        raw_depth = F.interpolate(raw_depth[None], (orig_h, orig_w), mode="bilinear", align_corners=False)[0, 0]
        raw_depth = raw_depth.detach().cpu().numpy()
        
        # 回收显存
        torch.cuda.empty_cache()

        # 保存原始深度数据
        original_depth = raw_depth.copy()
        return original_depth

    def generate(self, raw_image):
        """
        执行深度估计预测

        :param raw_image: 输入的原始图像（numpy数组）
        :return: 颜色化深度图（numpy数组）
        """
        orig_h, orig_w = raw_image.shape[:2]

        depth = self.model.infer_image(raw_image)

        hxw_depth = np.copy(depth)

        cmap = matplotlib.colormaps.get_cmap('Spectral')

        depth = (depth - depth.min()) / (depth.max() - depth.min()) * 255.0
        depth = depth.astype(np.uint8)

        depth = (cmap(depth)[:, :, :3] * 255)[:, :, ::-1].astype(np.uint8)
        # split_region = np.ones((raw_image.shape[0], 50, 3), dtype=np.uint8) * 255
        # combined_result = cv2.hconcat([raw_image, split_region, depth])
        return depth, hxw_depth




    

def main():


    # 定义模型和输入路径  depth_anything_v2_metric_hypersim_vitl   depth_anything_v2_metric_vkitti_vitl
    model_path = f"../models/depth_anything_v2_metric_hypersim_vitl.pth"  # 模型权重路径
    image_path = "/workspace/SpatialRGPT/demo_images/return10.png"  # 输入图像路径
    output_path = "/workspace/SpatialRGPT/server/colorized_depth.jpg"  # 输出深度图保存路径
    output_path_2 = "/workspace/SpatialRGPT/server/colorized_depth_2.jpg"  # 输出深度图保存路径



    # 检查输入图像是否存在
    if not os.path.exists(image_path):
        print(f"输入图像路径无效: {image_path}")
        return

    # 读取输入图像
    image = cv2.imread(image_path)
    if image is None:
        print(f"无法加载图像: {image_path}")
        return

    # 初始化深度预测器
    depth_predictor = DepthPredictor(model_path=model_path, device="cuda")

    # 生成深度图
    print("开始生成深度图...")
    depth_map = depth_predictor.predict(image)
    print("深度图生成完成！")

    # 保存生成的深度图
    cv2.imwrite(output_path, depth_map)
    print(f"深度图已保存至: {output_path}")


    # 生成深度图
    print("开始生成深度图...")
    depth_map_2, hxw_depth = depth_predictor.generate(image)
    print("深度图生成完成！")

    print("depth", hxw_depth)
        # 打印某个像素的深度值
    pixel_x, pixel_y = 250, 200  # 选取目标像素坐标
    depth_value = hxw_depth[pixel_y, pixel_x]  # 获取该像素的深度值

    print(f"Pixel at ({pixel_x}, {pixel_y}) has hxw_depth: {depth_value} meters")
   

    # 保存生成的深度图
    cv2.imwrite(output_path_2, depth_map_2)
    print(f"深度图2已保存至: {output_path_2}")


    



if __name__ == "__main__":
    main()

