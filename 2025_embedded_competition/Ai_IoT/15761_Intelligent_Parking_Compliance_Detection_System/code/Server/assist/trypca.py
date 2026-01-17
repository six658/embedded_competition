# %%
from xiaoandirect import utiles

import open3d as o3d
import numpy as np
from sklearn.cluster import DBSCAN
import matplotlib.pyplot as plt
from xiaoandirect import readexif
import os


pca_components_ = None
OUT_DIR = "./demo_out"
UPLOAD_DIR = "./uploads"
# %%
# 示例：从文件中加载点云数据

def pca_main(file = "image_20250325_185600.jpg",mask_num=int):
    angle_degs=[]
    for i in range(mask_num):        
        point_cloud_from_file = utiles.load_point_cloud_from_file(str(OUT_DIR +"/"+ file+ "/" + f"bike_point_cloud{i}.ply"))

        if point_cloud_from_file is None:
            print("加载点云数据失败")
            exit(1)

        # 检查点云是否为空
        if len(np.asarray(point_cloud_from_file.points)) == 0:
            print("点云数据为空")
            exit(1)

        try:
            # 去掉噪声点
            cl, ind = point_cloud_from_file.remove_statistical_outlier(nb_neighbors=20, std_ratio=2.0)
            point_cloud_from_file = point_cloud_from_file.select_by_index(ind)
            points = np.asarray(point_cloud_from_file.points)

            # 对点云数据进行坐标标准化
            points -= np.mean(points, axis=0)
            points /= np.max(np.abs(points))

            # 直接对所有点云数据计算 PCA
            from sklearn.decomposition import PCA
            # 执行 PCA
            pca = PCA(n_components=3)
            pca.fit(points)

            # 输出主要方向
            print(f"主要方向: {pca.components_}")
            pca_components_ = pca.components_[0]

        except Exception as e:
            print(f"处理过程中发生错误: {str(e)}")
            exit(1)

        pca_components_ = np.array(pca_components_)
        pca_components_ = np.array(
            [pca_components_[0], pca_components_[1], pca_components_[2]]
        )
        print(f"pca_components_(原始主方向): {pca_components_}")
        
        # 导入方向计算函数
        from xiaoandirect.calculate_direction import calculate_direction
        
        
        # 计算投影注意
        projection = [pca_components_[0],0, pca_components_[2]]
        # 单位化
        projection = projection / np.linalg.norm(projection)
        print(f"projection: {projection}")

        # 这里的单位向量是 z 轴方向
        unit_vector=np.array([0, 0, 1])
        #计算点积以及模
        dot_product = np.dot(projection, unit_vector)
        norm_projection = np.linalg.norm(projection)
        norm_unit = np.linalg.norm(unit_vector)

        if norm_projection == 0 or norm_unit == 0:
             angle_deg = 0
        else:
        # 计算夹角的余弦值
            cos_angle = dot_product / (norm_projection * norm_unit)

        # 防止浮点误差导致超出 [-1, 1] 范围
            cos_angle = np.clip(cos_angle, -1.0, 1.0)

        # 转换为角度
            angle_rad = np.arccos(cos_angle)
            angle_deg = np.degrees(angle_rad)
            
        print(f"角度{i}: {angle_deg}")
        angle_degs.append(angle_deg)
    return angle_degs


if __name__ == "__main__":
    pca_main(file="g98.jpg")