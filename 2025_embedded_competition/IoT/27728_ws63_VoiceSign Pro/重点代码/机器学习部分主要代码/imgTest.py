import cv2
import mediapipe as mp
import numpy as np
from typing import List, Tuple, Optional
import matplotlib.pyplot as plt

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
        找到图像中最显著的手
        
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
            print("未检测到手部")
            return None
        
        best_hand = None
        best_score = 0
        best_bbox = None
        best_handedness = None
        
        # 遍历所有检测到的手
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
            score = area * 0.7 + confidence * 0.2 + hand_confidence * 0.1
            
            print(f"手部 {i+1}: {hand_label}, 面积: {area:.2f}, 置信度: {confidence:.3f}, 综合得分: {score:.2f}")
            
            if score > best_score:
                best_score = score
                best_hand = hand_landmarks
                best_bbox = self.get_hand_bounding_box(hand_landmarks, image.shape)
                best_handedness = hand_label
        
        if best_hand is None:
            return None
        
        return image, best_hand, best_handedness, best_bbox
    
    def draw_hand_detection(self, image, hand_landmarks, handedness, bbox) -> np.ndarray:
        """
        在图像上绘制手部检测结果
        
        Args:
            image: 原始图像
            hand_landmarks: 手部关键点
            handedness: 手部类型
            bbox: 边界框
            
        Returns:
            标记后的图像
        """
        # 复制图像以避免修改原图
        result_image = image.copy()
        
        # 绘制手部关键点和连接线
        self.mp_drawing.draw_landmarks(
            result_image,
            hand_landmarks,
            self.mp_hands.HAND_CONNECTIONS,
            self.mp_drawing_styles.get_default_hand_landmarks_style(),
            self.mp_drawing_styles.get_default_hand_connections_style()
        )
        
        # 绘制边界框
        x, y, w, h = bbox
        cv2.rectangle(result_image, (x, y), (x + w, y + h), (0, 255, 0), 3)
        
        # 添加标签
        label = f"Most Prominent Hand: {handedness}"
        cv2.putText(result_image, label, (x, y - 10), 
                   cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 0), 2)
        
        return result_image
    
    def process_image(self, image_path: str, output_path: str = None, show_result: bool = True) -> Optional[List[float]]:
        """
        处理图像并显示结果
        
        Args:
            image_path: 输入图像路径
            output_path: 输出图像路径（可选）
            show_result: 是否显示结果
            
        Returns:
            YOLOv8格式的边界框坐标 [center_x, center_y, width, height] (归一化) 或 None
        """
        result = self.find_most_prominent_hand(image_path)
        
        if result is None:
            print("未能检测到手部或处理失败")
            return None
        
        image, hand_landmarks, handedness, bbox = result
        
        # 绘制检测结果
        result_image = self.draw_hand_detection(image, hand_landmarks, handedness, bbox)
        
        # 转换为YOLO格式
        yolo_bbox = self.convert_to_yolo_format(bbox, image.shape)
        
        # 保存结果
        if output_path:
            cv2.imwrite(output_path, result_image)
            print(f"结果已保存到: {output_path}")
        
        # 显示结果
        if show_result:
            # 转换颜色空间用于显示
            display_image = cv2.cvtColor(result_image, cv2.COLOR_BGR2RGB)
            
            plt.figure(figsize=(12, 8))
            plt.imshow(display_image)
            plt.title(f"Most Prominent Hand Detection - {handedness}")
            plt.axis('off')
            plt.tight_layout()
            plt.show()
        
        print(f"成功检测到最显著的手: {handedness}")
        print(f"边界框位置: x={bbox[0]}, y={bbox[1]}, width={bbox[2]}, height={bbox[3]}")
        
        # 返回YOLO格式的边界框
        return yolo_bbox

# 使用示例
def main():
    # 创建手部检测器
    detector = HandDetector(detection_confidence=0.7)
    
    # 处理图像
    image_path = "./2_1.jpg"  # 替换为你的图像路径
    output_path = "hand_detection_result.jpg"  # 输出路径
    
    try:
        yolo_bbox = detector.process_image(image_path, output_path, show_result=True)
        
        if yolo_bbox:
            print("\n" + "="*50)
            print("=== 最终YOLOv8格式输出 ===")
            print(f"[{yolo_bbox[0]:.6f}, {yolo_bbox[1]:.6f}, {yolo_bbox[2]:.6f}, {yolo_bbox[3]:.6f}]")
            print("格式说明: [中心x坐标(归一化), 中心y坐标(归一化), 宽度(归一化), 高度(归一化)]")
            print("="*50)
            
            # 可选：保存YOLOv8格式到文件
            yolo_output_file = "hand_detection_yolo.txt"
            with open(yolo_output_file, "w") as f:
                # 类别ID为0（手部），后面跟着归一化的边界框坐标
                f.write(f"0 {yolo_bbox[0]:.6f} {yolo_bbox[1]:.6f} {yolo_bbox[2]:.6f} {yolo_bbox[3]:.6f}\n")
            print(f"YOLOv8格式已保存到: {yolo_output_file}")
            
            # 输出标准YOLO格式（一行）
            print(f"\nYOLO标准格式输出:")
            print(f"0 {yolo_bbox[0]:.6f} {yolo_bbox[1]:.6f} {yolo_bbox[2]:.6f} {yolo_bbox[3]:.6f}")
            
        else:
            print("未能获取到YOLOv8格式的边界框")
            
    except Exception as e:
        print(f"处理过程中出现错误: {e}")
        print("请确保:")
        print("1. 图像文件存在且路径正确")
        print("2. 已安装所需的依赖包: pip install opencv-python mediapipe matplotlib")

if __name__ == "__main__":
    main()