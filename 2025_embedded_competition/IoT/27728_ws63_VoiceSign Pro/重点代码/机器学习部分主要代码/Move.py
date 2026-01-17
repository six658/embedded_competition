import os
import shutil

# 获取当前目录
current_dir = os.getcwd()

# 定义目标文件夹
train_dir = os.path.join(current_dir, 'trains', 'images')
test_dir = os.path.join(current_dir, 'test', 'images')
valid_dir = os.path.join(current_dir, 'valid', 'images')

# 确保目标文件夹存在，如果不存在则创建它们
os.makedirs(train_dir, exist_ok=True)
os.makedirs(test_dir, exist_ok=True)
os.makedirs(valid_dir, exist_ok=True)

# 遍历文件夹 "1" 到 "48"
for folder_num in range(1, 27):
    folder_name = str(folder_num)  # 文件夹名称为 1、2、3...48
    folder_path = os.path.join(current_dir, folder_name)  # 获取文件夹的路径
    
    # 检查文件夹是否存在
    if os.path.isdir(folder_path):
        # 获取文件夹中的所有图片文件
        images = [f for f in os.listdir(folder_path) if f.lower().endswith(('.jpg', '.jpeg', '.png', '.bmp'))]
        
        # 遍历文件夹中的每个图片文件
        for index, image_name in enumerate(images):
            # 构造原始文件的完整路径
            old_image_path = os.path.join(folder_path, image_name)
            
            # 根据图片的索引分配到训练集、测试集和验证集
            if index < 4:
                # 前 4 张图片，放入 trains/images 文件夹
                new_image_path = os.path.join(train_dir, image_name)
            elif index < 6:
                # 第 5-6 张图片，放入 test/images 文件夹
                new_image_path = os.path.join(test_dir, image_name)
            else:
                # 剩下的图片，放入 valid/images 文件夹
                new_image_path = os.path.join(valid_dir, image_name)
            
            # 移动文件到相应的文件夹
            shutil.move(old_image_path, new_image_path)
            print(f"Moved: {old_image_path} -> {new_image_path}")
    else:
        print(f"Folder {folder_name} does not exist.")
