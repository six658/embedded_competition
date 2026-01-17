import os

# 获取当前目录
current_dir = os.getcwd()

# 遍历文件夹"1"到"48"
for folder_num in range(1, 27):
    folder_name = str(folder_num)  # 文件夹名称为1、2、3...48
    folder_path = os.path.join(current_dir, folder_name)  # 获取文件夹的路径
    
    # 检查文件夹是否存在
    if os.path.isdir(folder_path):
        # 获取文件夹中的所有图片文件
        images = [f for f in os.listdir(folder_path) if f.lower().endswith(('.jpg', '.jpeg', '.png', '.bmp'))]
        
        # 遍历文件夹中的每个图片文件
        for index, image_name in enumerate(images):
            # 构造新的文件名
            new_name = f"{folder_num}_{index + 1}.jpg"
            old_image_path = os.path.join(folder_path, image_name)
            new_image_path = os.path.join(folder_path, new_name)
            
            # 重命名图片文件
            os.rename(old_image_path, new_image_path)
            print(f"Renamed: {old_image_path} -> {new_image_path}")
    else:
        print(f"Folder {folder_name} does not exist.")
