import cv2
import mediapipe as mp
import numpy as np
from typing import List, Tuple, Optional
import matplotlib.pyplot as plt
import os
import glob
from pathlib import Path

class HandDetector:
    def __init__(self, detection_confidence=0.7, tracking_confidence=0.5):
        """
        初始化手部检测器
        
        Args:
            detection_confidence: 检测置信度阈值
            tracking_confidence: 跟踪置信度阈值
        """
        self.mp_hands = mp.solutions.hands
        self.hands = self.mp_hands.Hands(
            static_image_mode=True,
            max_num_hands=10,
            min_detection_confidence=detection_confidence,
            min_tracking_confidence=tracking_confidence
        )
        self.mp_drawing = mp.solutions.drawing_utils
        self.mp_drawing_styles = mp.solutions.drawing_styles
    
    def calculate_hand_area(self, landmarks, image_shape) -> float:
        """
        计算手部区域面积（用于判断显著性）
        
        Args:
            landmarks: 手部关键点
            image_shape: 图像尺寸
            
        Returns:
            手部区域面积
        """
        h, w = image_shape[:2]
        
        # 获取所有关键点的坐标
        x_coords = [landmark.x * w for landmark in landmarks.landmark]
        y_coords = [landmark.y * h for landmark in landmarks.landmark]
        
        # 计算边界框面积
        min_x, max_x = min(x_coords), max(x_coords)
        min_y, max_y = min(y_coords), max(y_coords)
        
        area = (max_x - min_x) * (max_y - min_y)
        return area
    
    def calculate_hand_confidence(self, landmarks) -> float:
        """
        计算手部检测的总体置信度
        
        Args:
            landmarks: 手部关键点
            
        Returns:
            平均置信度
        """
        # 计算所有关键点的平均置信度
        confidences = [landmark.z for landmark in landmarks.landmark]
        return np.mean(confidences)
    
    def get_hand_bounding_box(self, landmarks, image_shape) -> Tuple[int, int, int, int]:
        """
        获取手部边界框
        
        Args:
            landmarks: 手部关键点
            image_shape: 图像尺寸
            
        Returns:
            边界框坐标 (x, y, width, height)
        """
        h, w = image_shape[:2]
        
        x_coords = [landmark.x * w for landmark in landmarks.landmark]
        y_coords = [landmark.y * h for landmark in landmarks.landmark]
        
        min_x, max_x = int(min(x_coords)), int(max(x_coords))
        min_y, max_y = int(min(y_coords)), int(max(y_coords))
        
        # 添加一些边距
        margin = 20
        min_x = max(0, min_x - margin)
        min_y = max(0, min_y - margin)
        max_x = min(w, max_x + margin)
        max_y = min(h, max_y + margin)
        
        return min_x, min_y, max_x - min_x, max_y - min_y
    
    def convert_to_yolo_format(self, bbox, image_shape) -> List[float]:
        """
        将边界框转换为YOLOv8格式
        
        Args:
            bbox: 边界框坐标 (x, y, width, height)
            image_shape: 图像尺寸
            
        Returns:
            YOLOv8格式的边界框 [center_x, center_y, width, height] (归一化)
        """
        h, w = image_shape[:2]
        x, y, box_w, box_h = bbox
        
        # 计算中心点坐标
        center_x = x + box_w / 2
        center_y = y + box_h / 2
        
        # 归一化到0-1范围
        center_x_norm = center_x / w
        center_y_norm = center_y / h
        width_norm = box_w / w
        height_norm = box_h / h
        
        return [center_x_norm, center_y_norm, width_norm, height_norm]
    
    def find_most_prominent_hand(self, image_path: str) -> Optional[Tuple]:
        """
        找到图像中最显著的手（只返回一个最佳结果）
        
        Args:
            image_path: 图像路径
            
        Returns:
            最显著手的信息 (image, landmarks, handedness, bbox) 或 None
        """
        # 读取图像
        image = cv2.imread(image_path)
        if image is None:
            print(f"无法读取图像: {image_path}")
            return None
        
        # 转换颜色空间
        rgb_image = cv2.cvtColor(image, cv2.COLOR_BGR2RGB)
        
        # 检测手部
        results = self.hands.process(rgb_image)
        
        if not results.multi_hand_landmarks:
            return None
        
        best_hand = None
        best_score = 0
        best_bbox = None
        best_handedness = None
        
        # 遍历所有检测到的手，只保留最佳的一个
        for i, hand_landmarks in enumerate(results.multi_hand_landmarks):
            # 计算手部面积
            area = self.calculate_hand_area(hand_landmarks, image.shape)
            
            # 计算置信度
            confidence = self.calculate_hand_confidence(hand_landmarks)
            
            # 获取手部类型（左手/右手）
            handedness = results.multi_handedness[i]
            hand_label = handedness.classification[0].label
            hand_confidence = handedness.classification[0].score
            
            # 综合评分（面积权重更高，因为通常更大的手更显著）
            # 增加面积权重以确保选择最显著的手
            score = area * 0.8 + confidence * 0.15 + hand_confidence * 0.05
            
            if score > best_score:
                best_score = score
                best_hand = hand_landmarks
                best_bbox = self.get_hand_bounding_box(hand_landmarks, image.shape)
                best_handedness = hand_label
        
        if best_hand is None:
            return None
        
        return image, best_hand, best_handedness, best_bbox
    
    def process_image_for_yolo(self, image_path: str) -> Optional[List[float]]:
        """
        处理单张图像并返回唯一的最佳YOLOv8格式边界框
        
        Args:
            image_path: 输入图像路径
            
        Returns:
            YOLOv8格式的边界框坐标 [center_x, center_y, width, height] (归一化) 或 None
            注意：即使检测到多个手部，也只返回最显著的一个
        """
        result = self.find_most_prominent_hand(image_path)
        
        if result is None:
            return None
        
        image, hand_landmarks, handedness, bbox = result
        
        # 转换为YOLO格式
        yolo_bbox = self.convert_to_yolo_format(bbox, image.shape)
        
        return yolo_bbox

class BatchHandProcessor:
    def __init__(self, detection_confidence=0.7, tracking_confidence=0.5):
        """
        初始化批量处理器
        """
        self.detector = HandDetector(detection_confidence, tracking_confidence)
        self.processed_count = 0
        self.success_count = 0
        self.failed_images = []
    
    def extract_image_number(self, filename: str) -> str:
        """
        从文件名中提取'_'前的序号
        
        Args:
            filename: 文件名
            
        Returns:
            序号字符串
        """
        base_name = os.path.splitext(filename)[0]  # 去掉扩展名
        if '_' in base_name:
            return base_name.split('_')[0]
        else:
            return base_name
    
    def get_image_files(self, base_dir: str) -> List[str]:
        """
        获取所有需要处理的图像文件路径
        
        Args:
            base_dir: 基础目录路径
            
        Returns:
            图像文件路径列表
        """
        image_files = []
        target_folders = ['test', 'trains', 'valid']
        
        for folder in target_folders:
            images_dir = os.path.join(base_dir, folder, 'images')
            if os.path.exists(images_dir):
                # 支持常见的图像格式
                for ext in ['*.jpg', '*.jpeg', '*.png', '*.bmp', '*.tiff']:
                    pattern = os.path.join(images_dir, ext)
                    image_files.extend(glob.glob(pattern))
                    # 同时支持大写扩展名
                    pattern_upper = os.path.join(images_dir, ext.upper())
                    image_files.extend(glob.glob(pattern_upper))
                print(f"在 {images_dir} 中找到 {len(glob.glob(os.path.join(images_dir, '*')))} 个文件")
            else:
                print(f"目录不存在: {images_dir}")
        
        return image_files
    
    def create_output_directories(self, base_dir: str):
        """
        创建输出目录结构
        
        Args:
            base_dir: 基础目录路径
        """
        target_folders = ['test', 'trains', 'valid']
        
        for folder in target_folders:
            labels_dir = os.path.join(base_dir, folder, 'labels')
            os.makedirs(labels_dir, exist_ok=True)
            print(f"创建/确认目录: {labels_dir}")
    
    def process_single_image(self, image_path: str, output_dir: str) -> bool:
        """
        处理单张图像，确保只输出一个最佳结果
        
        Args:
            image_path: 图像路径
            output_dir: 输出目录
            
        Returns:
            是否处理成功
        """
        try:
            # 获取文件名和序号
            filename = os.path.basename(image_path)
            image_number = self.extract_image_number(filename)
            
            # 处理图像，只返回最佳的一个手部检测结果
            yolo_bbox = self.detector.process_image_for_yolo(image_path)
            
            if yolo_bbox is None:
                print(f"未检测到手部: {filename}")
                return False
            
            # 生成输出文件名
            base_name = os.path.splitext(filename)[0]
            output_filename = f"{base_name}.txt"
            output_path = os.path.join(output_dir, output_filename)
            
            # 保存结果 - 只保存一个最佳结果
            with open(output_path, 'w', encoding='utf-8') as f:
                # 格式: 序号 center_x center_y width height
                f.write(f"{image_number} {yolo_bbox[0]:.6f} {yolo_bbox[1]:.6f} {yolo_bbox[2]:.6f} {yolo_bbox[3]:.6f}\n")
            
            print(f"✓ 处理成功: {filename} -> {output_filename} (单一最佳结果)")
            return True
            
        except Exception as e:
            print(f"✗ 处理失败: {filename}, 错误: {e}")
            return False
    
    def process_all_images(self, base_dir: str = "."):
        """
        批量处理所有图像
        
        Args:
            base_dir: 基础目录路径，默认为当前目录
        """
        print("="*60)
        print("开始批量处理手部检测...")
        print("="*60)
        
        # 创建输出目录
        self.create_output_directories(base_dir)
        
        # 获取所有图像文件
        image_files = self.get_image_files(base_dir)
        
        if not image_files:
            print("未找到任何图像文件！")
            print("请确保目录结构如下:")
            print("  - test/images/")
            print("  - trains/images/")
            print("  - valid/images/")
            return
        
        print(f"共找到 {len(image_files)} 张图像需要处理")
        print("-" * 60)
        
        # 处理每张图像
        for image_path in image_files:
            self.processed_count += 1
            
            # 确定输出目录
            if '/test/images/' in image_path.replace('\\', '/'):
                output_dir = os.path.join(base_dir, 'test', 'labels')
            elif '/trains/images/' in image_path.replace('\\', '/'):
                output_dir = os.path.join(base_dir, 'trains', 'labels')
            elif '/valid/images/' in image_path.replace('\\', '/'):
                output_dir = os.path.join(base_dir, 'valid', 'labels')
            else:
                print(f"无法确定输出目录: {image_path}")
                continue
            
            # 处理图像
            if self.process_single_image(image_path, output_dir):
                self.success_count += 1
            else:
                self.failed_images.append(image_path)
            
            # 显示进度
            if self.processed_count % 10 == 0:
                print(f"进度: {self.processed_count}/{len(image_files)} ({self.processed_count/len(image_files)*100:.1f}%)")
        
        # 显示总结
        print("\n" + "="*60)
        print("批量处理完成！")
        print("="*60)
        print(f"总共处理: {self.processed_count} 张图像")
        print(f"成功处理: {self.success_count} 张图像")
        print(f"失败处理: {len(self.failed_images)} 张图像")
        print(f"成功率: {self.success_count/self.processed_count*100:.1f}%")
        
        if self.failed_images:
            print("\n失败的图像:")
            for img in self.failed_images:
                print(f"  - {os.path.basename(img)}")
        
        print("\n输出文件位置:")
        print("  - test/labels/")
        print("  - trains/labels/")
        print("  - valid/labels/")
        print("\n输出格式: 序号 center_x center_y width height")
        print("注意: 每个图像只输出一个最佳手部检测结果")

def main():
    """
    主函数 - 批量处理手部检测，每张图像只输出一个最佳结果
    """
    # 创建批量处理器
    processor = BatchHandProcessor(detection_confidence=0.7)
    
    # 设置基础目录（当前目录）
    base_directory = "."
    
    print("="*60)
    print("批量手部检测 - 单一最佳结果模式")
    print("每张图像只会输出一个最显著的手部检测结果")
    print("="*60)
    
    # 开始批量处理
    processor.process_all_images(base_directory)

if __name__ == "__main__":
    main()