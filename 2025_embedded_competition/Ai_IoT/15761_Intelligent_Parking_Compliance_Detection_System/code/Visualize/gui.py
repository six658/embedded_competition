# gui.py
from PyQt5.QtWidgets import QWidget, QVBoxLayout, QHBoxLayout
from PyQt5.QtCore import pyqtSignal, QObject
from viewer.image_viewer import ImageViewer
from viewer.text_display import TextDisplay
from viewer.pointcloud_viewer import PointCloudViewer

class GuiBridge(QObject):
    image1_signal = pyqtSignal(object)
    image2_signal = pyqtSignal(object)
    text_signal = pyqtSignal(str)
    pointcloud_signal = pyqtSignal(object, object)

class MainWindow(QWidget):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("WebSocket 图形客户端")
        self.setGeometry(100, 100, 1200, 800)

        layout = QHBoxLayout()

        # 左侧：两个图像区域 + 文本区域
        left_layout = QVBoxLayout()
        self.image_viewer_1 = ImageViewer()
        self.image_viewer_2 = ImageViewer()
        self.text_display = TextDisplay()
        left_layout.addWidget(self.image_viewer_1, 50)
        left_layout.addWidget(self.image_viewer_2, 50)
        left_layout.addWidget(self.text_display, 10)

        # 右侧：点云显示区域
        self.pointcloud_viewer = PointCloudViewer()
        layout.addLayout(left_layout, 1)
        layout.addWidget(self.pointcloud_viewer, 1)

        self.setLayout(layout)

        # 信号桥
        self.bridge = GuiBridge()
        self.bridge.image1_signal.connect(self.image_viewer_1.update_image)
        self.bridge.image2_signal.connect(self.image_viewer_2.update_image)
        self.bridge.text_signal.connect(self.text_display.update_text)
        self.bridge.pointcloud_signal.connect(self.pointcloud_viewer.update_pointcloud)
