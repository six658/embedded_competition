import open3d as o3d
import numpy as np
from functools import partial
from PyQt5.QtWidgets import QPushButton, QVBoxLayout, QWidget

class PointCloudViewer(QWidget):
    def __init__(self):
        super().__init__()
        self.setLayout(QVBoxLayout())

        # 存储多个点云数据和按钮
        self.pointclouds = []  # 用于存储多个点云数据
        self.mask_buffers = []  # 用于存储多个掩膜数据
        self.buttons = []  # 用于存储按钮

        # 创建显示点云按钮
        self.btn = QPushButton("显示点云")
        self.btn.clicked.connect(self.show_pointcloud_buttons)  # 连接点击信号
        self.layout().addWidget(self.btn)

        # 创建清空按钮
        self.clear_btn = QPushButton("清空点云")
        self.clear_btn.clicked.connect(self.clear_all)  # 清空点云和按钮
        self.layout().addWidget(self.clear_btn)

    def update_pointcloud(self, pcd_np_arrays, mask_np_arrays=None):
        """
        更新多个点云数据，接收点云列表
        :param pcd_np_arrays: 多个点云数据的列表
        :param mask_np_arrays: 可选的掩膜数据（列表）
        """
        self.pointclouds = pcd_np_arrays  # 存储多个点云
        self.mask_buffers = mask_np_arrays if mask_np_arrays is not None else []  # 存储多个掩膜
        self.create_buttons()  # 创建按钮，显示每个点云

    def create_buttons(self):
        """
        创建按钮，每个按钮对应一个点云
        """
        for i, pcd in enumerate(self.pointclouds):
            btn = QPushButton(f"显示点云 {i+1}")
            try:
                # 执行代码块
                btn.clicked.connect(lambda checked, i=i: self.show_pointcloud(i))  # 传递索引
                #btn.clicked.connect(partial(self.show_pointcloud, i=i))
                self.layout().addWidget(btn)
                self.buttons.append(btn)
            except Exception as e:
                print(f"An error occurred: {e}")


    def show_pointcloud_buttons(self):
        """
        显示多个按钮，每个按钮对应一个点云
        """
        self.create_buttons()

    def clear_all(self):
        """
        清除所有按钮和点云数据缓存
        """
        # 清除所有显示的按钮
        for btn in self.buttons:
            btn.deleteLater()  # 删除按钮
        self.buttons.clear()  # 清空按钮列表

        # 清空点云和掩膜数据
        self.pointclouds.clear()
        self.mask_buffers.clear()

        # 如果你有其他组件也需要重置，可以在这里进行清空或重置
        print("点云缓存区已清空，所有按钮已删除。")

    def show_pointcloud(self, index):
        """
        显示指定索引的点云
        :param index: 点云的索引
        """
        if index < 0 or index >= len(self.pointclouds):
            print("无效的点云索引")
            return

        # 获取对应的点云和掩膜数据
        pcd = self.pointclouds[index]  # 获取对应的点云
        mask = self.mask_buffers[index] if index < len(self.mask_buffers) else None  # 获取掩膜数据

        # 提取点云坐标和颜色
        if pcd.shape[1] == 6:  # 点云数据包括 [x, y, z, r, g, b]
            xyz = pcd[:, :3]  # 提取点坐标
            rgb = pcd[:, 3:]  # 提取点颜色
        else:  # 点云数据只有 [x, y, z]
            xyz = pcd
            rgb = np.ones_like(xyz) * 0.7  # 默认灰色

        # 应用掩膜：掩膜为 1 的点变为红色
        if mask is not None and len(mask) == len(xyz):
            mask = mask.astype(bool).flatten()
            rgb[mask] = [1.0, 0.0, 0.0]  # 红色

        # 构建 Open3D 点云对象
        pcd_display = o3d.geometry.PointCloud()
        pcd_display.points = o3d.utility.Vector3dVector(xyz)
        pcd_display.colors = o3d.utility.Vector3dVector(rgb)

        # 显示点云
        o3d.visualization.draw_geometries([pcd_display], window_name=f"点云展示 {index + 1}")
