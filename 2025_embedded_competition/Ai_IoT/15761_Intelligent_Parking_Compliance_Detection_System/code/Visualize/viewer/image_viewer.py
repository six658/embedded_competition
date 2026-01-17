
from PyQt5.QtWidgets import QLabel
from PyQt5.QtGui import QPixmap, QImage
from PyQt5.QtCore import Qt
import cv2
import numpy as np

class ImageViewer(QLabel):
    def __init__(self):
        super().__init__()
        self.setText("等待图像...")
        self.setAlignment(Qt.AlignCenter)

    def update_image(self, img_array):
        # 如果传入的是 BGR 格式（常见于 OpenCV 解码），先转为 RGB
        if img_array.shape[2] == 3:
            img_rgb = cv2.cvtColor(img_array, cv2.COLOR_BGR2RGB)
        else:
            img_rgb = img_array  # 假设已是 RGB 格式

        h, w, ch = img_rgb.shape
        bytes_per_line = ch * w
        q_img = QImage(img_rgb.data, w, h, bytes_per_line, QImage.Format_RGB888)

        # 设置到 QLabel 中（自适应缩放）
        self.setPixmap(QPixmap.fromImage(q_img).scaled(
            self.size(), Qt.KeepAspectRatio, Qt.SmoothTransformation
        ))
