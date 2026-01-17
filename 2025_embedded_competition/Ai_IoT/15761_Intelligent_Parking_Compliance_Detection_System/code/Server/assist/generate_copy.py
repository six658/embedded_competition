# %%
# Cell 1: Import necessary libraries
import numpy as np
import cv2
import os
import open3d as o3d
#from segmenter_boxes import SegmentationTool
from depth_predictor import DepthPredictor
from utils.vlm_utils import encode_image_to_base64, get_detection_bbox, convert_to_bbox
import torch
import gc
from PIL import Image
import requests
import base64
from PIL.ExifTags import TAGS

def load_image(image_path):
    """从文件路径加载图像。

    Args:
        image_path (str): 图像文件的路径

    Returns:
        numpy.ndarray: 加载的图像数组

    Raises:
        FileNotFoundError: 当图像文件无法读取时抛出
    """
    # 转换绝对路径
    image_path = os.path.abspath(image_path)
    image = cv2.imread(image_path)
    if image is None:
        raise FileNotFoundError(f"无法读取图像文件: {image_path}")
    return image


def predict_depth(depth_predictor, image):
    """预测图像的深度图。

    Args:
        depth_predictor (DepthPredictor): 深度预测器实例
        image (numpy.ndarray): 输入图像

    Returns:
        numpy.ndarray: 预测的深度图

    Raises:
        RuntimeError: 当深度预测失败时抛出
    """
    try:
        depth_map = depth_predictor.predict(image)
        return depth_map
    except Exception as e:
        raise RuntimeError(f"预测深度图失败: {e}")


def depth_to_point_cloud(depth_map, image, focal_length=600.0):
    """将深度图和RGB图像转换为点云。

    Args:
        depth_map (numpy.ndarray): 2D深度图数组
        image (numpy.ndarray): 3D RGB图像数组
        focal_length (float): 相机焦距

    Returns:
        tuple: 包含以下元素的元组:
            - points (numpy.ndarray): 形状为(N, 3)的数组，表示点云的3D坐标
            - colors (numpy.ndarray): 形状为(N, 3)的数组，表示点云的RGB颜色

    Notes:
        该函数首先将RGB图像转换为正确的颜色空间，然后创建深度图和RGB图像的Open3D
        Image对象。接着创建RGBD图像，设置相机内参，最后生成并返回点云数据。
    """
     # 将BGR格式的图像转换为RGB格式（OpenCV默认是BGR格式）
    image = cv2.cvtColor(image, cv2.COLOR_BGR2RGB)
    # 创建Open3D深度图像对象，确保深度数据为float32类型
    depth_o3d = o3d.geometry.Image(depth_map.astype(np.float32))
    color_o3d = o3d.geometry.Image(image.astype(np.uint8))
    rgbd_image = o3d.geometry.RGBDImage.create_from_color_and_depth(
        color_o3d, depth_o3d, convert_rgb_to_intensity=False
    )

    #创建相机内参对象
    intrinsic = o3d.camera.PinholeCameraIntrinsic()
    # 设置相机内参
    # width和height是图像的宽高
    # fx和fy是x和y方向的焦距（这里使用相同的焦距值）
    # cx和cy是图像中心点（通常是图像的中心）
    intrinsic.set_intrinsics(
        width=depth_map.shape[1],
        height=depth_map.shape[0],
        fx=focal_length,
        fy=focal_length,
        cx=depth_map.shape[1] / 2,
        cy=depth_map.shape[0] / 2,
    )
    pcd = o3d.geometry.PointCloud.create_from_rgbd_image(rgbd_image, intrinsic)
    points = np.asarray(pcd.points)
    colors = np.asarray(pcd.colors)

    return points, colors


def save_point_cloud(points, colors, filename="point_cloud.ply"):
    """保存点云数据到文件。

    Args:
        points (numpy.ndarray): 点云坐标数组，形状为(N, 3)
        colors (numpy.ndarray): 点云颜色数组，形状为(N, 3)
        filename (str, optional): 输出文件名. 默认为"point_cloud.ply"
    """
    point_cloud = o3d.geometry.PointCloud()
    point_cloud.points = o3d.utility.Vector3dVector(points)
    point_cloud.colors = o3d.utility.Vector3dVector(colors)
    o3d.io.write_point_cloud(filename, point_cloud)
    print(f"3D点云已保存至: {filename}")

def read_exif(image_path):
    """Extract focal length from EXIF data in JPG files.

    Args:
        image_path (str): Path to the JPG file.

    Returns:
        tuple: (focal_length, status)
            - focal_length (float): The focal length in mm if found, None otherwise
            - status (str): Status message indicating success or error
    """
    try:
        # 打开图片
        image = Image.open(image_path)
        
        # 获取EXIF数据
        exif_data = image._getexif()
        #不能用getexif()，虽然是新api，但是读取到的信息少很多
        # print(f"Raw EXIF 数据: {exif_data}/n")

        if exif_data is not None:
            # 将 EXIF 标签 ID 转换为可读的标签名称
            exif = {}
            for tag_id, value in exif_data.items():
                # print(tag_id, value)
                tag = TAGS.get(tag_id, tag_id)
                # TAGS - 这是PIL库提供的一个字典，包含了EXIF标签ID到可读名称的映射
                exif[tag] = value
            return exif
        else:
            print("该图片没有 EXIF 信息。")
            return None
        
    except Exception as e:
        print(f"读取 EXIF 信息时出错: {e}")
        return None, f"错误: {str(e)}"



def main(
    image_path="../demo_images/return17.jpg", output_path="../demo_out/return17"#TODO:修改路径
):
    """主函数，用于执行整个流程。

    Args:
        image_path (str): 输入图像文件路径
        output_path (str): 输出文件夹路径
    """

    #初始化深度预测器
    depth_predictor = DepthPredictor()
    # 计算output_path的绝对路径,如果不存在则创建
    output_path = os.path.abspath(output_path)
    os.makedirs(output_path, exist_ok=True)
    raw_image = load_image(image_path)

    # 发送POST请求到mask_rcnn服务器获取掩膜数据
    try:
        url = "http://120.77.172.237:5000/predict"   
        with open(image_path, "rb") as image_file:
            encoded_string = base64.b64encode(image_file.read()).decode('utf-8')

        payload = {"image": encoded_string}
        headers = {"Content-Type": "application/json"}

        #获取到的掩膜
        response = requests.post(url, json=payload, headers=headers)
    except Exception as e:
        raise RuntimeError(f"掩膜数据请求错误: {e}")
    
    # 检查响应状态码
    response_json = response.json()
    # 增加对status字段的判断
    if response_json.get("status") == "error":
        error_msg = response_json.get("error") or response_json.get("message") or "未知错误"
        raise RuntimeError(f"掩膜处理失败: {error_msg}")
    print("掩膜获取成功")


    # 获取排序好的掩膜
    masks = response.json().get("masks", [])
    if not masks:
        print("掩膜数据为空")
        raise RuntimeError("掩膜数据为空")

    '''
    开始逐个处理掩膜
    '''
    mask_num = len(masks)
    decoded_masks=[]#处理后的掩膜列表
    # 处理每一个掩膜
    i=0
    for mask in masks:
        mask = mask.get("mask_rle", {}).get("counts", "")
        if not mask:
            print("掩膜数据为空")
            raise RuntimeError("掩膜数据为空")
        
        # 1.解码掩膜数据
        byte_data = base64.b64decode(mask)
        flat_mask = np.unpackbits(np.frombuffer(byte_data, dtype=np.uint8))
        mask_shape = response.json().get("masks", [])[0].get("mask_rle", {}).get("size", "")
        total_pixels = mask_shape[0] * mask_shape[1]
        flat_mask = flat_mask[:total_pixels]
        decoded_mask = flat_mask.reshape(mask_shape, order='F')
        print(f"解码掩膜数据成功,掩膜形状: {decoded_mask.shape}")#掩膜形状: (1205, 720)

        # 2. 定一个阈值，确保掩膜是二值的（0或1）
        bike_mask_binary = np.where(decoded_mask > 0.6, 1, 0).astype(np.uint8)

        # 3. 将掩膜转换为RGB格式,并保存单个图像
        decoded_mask_rgb=np.stack([bike_mask_binary]*3, axis=-1)
        bike_mask_rgb = raw_image * decoded_mask_rgb
        cv2.imwrite(os.path.join(output_path, f"mask_{i}.jpg"), bike_mask_rgb)

        # 4. 将掩膜添加到列表中
        decoded_masks.append(bike_mask_binary)
        i+=1

    decoded_masks=np.array(decoded_masks)  # 转换为numpy数组
    decoded_masks=np.where(decoded_masks > 0.6, 1, 0).astype(np.uint8)
    # 将所有掩膜合并为一个掩膜
    decoded_all_mask=np.bitwise_or.reduce(decoded_masks, axis=0)
    # 扩展掩膜维度
    decoded_all_mask_rgb = np.stack([decoded_all_mask]*3, axis=-1)  # (H, W) -> (H, W, 3)
    # 应用掩膜，提取图像中车辆区域
    bike_mask_rgb = raw_image * decoded_all_mask_rgb  # 逐像素乘法


    # 保存原图和电动车掩膜提取后的结果
    cv2.imwrite(os.path.join(output_path, "raw_image.jpg"), raw_image)
    cv2.imwrite(os.path.join(output_path, "bike_mask.jpg"), bike_mask_rgb)

    # 获取原始深度图
    original_depth = predict_depth(depth_predictor, raw_image)

    #默认焦距
    focal_length = 600    

    # 获取全图点云数据
    points, colors = depth_to_point_cloud(original_depth, raw_image, focal_length=focal_length)

    # 保存点云数据到output_path
    save_point_cloud(points, colors, filename=os.path.join(output_path, "point_cloud.ply"))
    
    # 单独获取车身的点云数据
    # 通过bike_mask,只保留车身的图像original_depth
    for i in range(mask_num):
        bike_depth = original_depth.copy()
        bike_depth[decoded_masks[i] == 0] = 0
        # 获取车身的点云数据
        bike_points, bike_colors = depth_to_point_cloud(bike_depth, bike_mask_rgb, focal_length=600.0)
        # 保存车身的点云数据
        save_point_cloud(bike_points, bike_colors, filename=os.path.join(output_path, f"bike_point_cloud{i}.ply"))

    print("保存成功")

    # 每次结束后释放内存
    del bike_mask_binary, original_depth, raw_image, points, colors
    # 回收显存
    torch.cuda.empty_cache()
    return mask_num

