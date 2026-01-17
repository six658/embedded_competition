#coding:utf-8
import os
import cv2
from ultralytics import YOLO
from pathlib import Path

def process_images_in_folder(model_path, base_dir):
    # 加载预训练模型
    model = YOLO(model_path, task='detect')
    
    # 定义要处理的文件夹
    folders = ['test', 'trains', 'valid']
    
    # 支持的图片格式
    image_extensions = ['.jpg', '.jpeg', '.png', '.bmp', '.tiff', '.webp']
    
    # 统计信息
    total_processed = 0
    success_count = 0
    failed_files = []
    folder_stats = {}
    
    for folder in folders:
        # 构建images文件夹路径
        images_folder = os.path.join(base_dir, folder, 'images')
        # 构建labels文件夹路径
        labels_folder = os.path.join(base_dir, folder, 'labels')
        
        if not os.path.exists(images_folder):
            print(f"文件夹不存在: {images_folder}")
            continue
        
        # 确保labels文件夹存在
        if not os.path.exists(labels_folder):
            os.makedirs(labels_folder)
            print(f"创建labels文件夹: {labels_folder}")
        
        print(f"正在处理文件夹: {images_folder}")
        
        # 当前文件夹的统计
        folder_total = 0
        folder_success = 0
        folder_failed = []
        
        # 遍历images文件夹中的所有图片
        for filename in os.listdir(images_folder):
            # 检查是否为图片文件
            if not any(filename.lower().endswith(ext) for ext in image_extensions):
                continue
            
            img_path = os.path.join(images_folder, filename)
            folder_total += 1
            total_processed += 1
            
            try:
                # 处理单张图片
                success = process_single_image(model, img_path, filename, labels_folder)
                if success:
                    folder_success += 1
                    success_count += 1
                    print(f"✓ 已处理: {filename}")
                else:
                    folder_failed.append(filename)
                    failed_files.append(f"{folder}/{filename}")
                    print(f"✗ 处理失败: {filename}")
                
            except Exception as e:
                folder_failed.append(filename)
                failed_files.append(f"{folder}/{filename}")
                print(f"✗ 处理图片 {filename} 时出错: {e}")
        
        # 保存当前文件夹的统计信息
        folder_stats[folder] = {
            'total': folder_total,
            'success': folder_success,
            'failed': folder_failed,
            'success_rate': (folder_success / folder_total * 100) if folder_total > 0 else 0
        }
        
        print(f"文件夹 {folder} 处理完成: {folder_success}/{folder_total} 成功")
    
    # 输出最终统计结果
    print_final_statistics(total_processed, success_count, failed_files, folder_stats)

def process_single_image(model, img_path, filename, labels_folder):
    try:
        # 检测图片
        results = model(img_path)
        
        # 获取检测结果
        boxes = results[0].boxes.xyxy if results[0].boxes is not None else []
        confs = results[0].boxes.conf if results[0].boxes is not None else []
        cls_ids = results[0].boxes.cls if results[0].boxes is not None else []
        
        # 获取图片尺寸
        img = cv2.imread(img_path)
        if img is None:
            print(f"无法读取图片: {img_path}")
            return False
        
        img_height, img_width, _ = img.shape
        
        # 提取图片名称中"_"前的序号
        base_name = os.path.splitext(filename)[0]  # 去掉文件扩展名
        
        # 查找第一个下划线的位置
        if '_' in base_name:
            image_id = base_name.split('_')[0]
        else:
            # 如果没有下划线，使用整个文件名（不含扩展名）
            image_id = base_name
        
        # 准备输出数据 - 只保存一个检测结果
        output_line = ""
        
        # 如果有检测结果，只保存置信度最高的那个
        if len(boxes) > 0:
            # 找到置信度最高的检测结果
            best_idx = 0
            best_conf = float(confs[0])
            
            for i in range(1, len(boxes)):
                if float(confs[i]) > best_conf:
                    best_conf = float(confs[i])
                    best_idx = i
            
            # 获取最佳检测结果
            x1, y1, x2, y2 = boxes[best_idx]
            conf = confs[best_idx]
            cls_id = cls_ids[best_idx]
            
            # 转换为YOLOv8格式
            x_center = float((x1 + x2) / 2.0 / img_width)
            y_center = float((y1 + y2) / 2.0 / img_height)
            w = float((x2 - x1) / img_width)
            h = float((y2 - y1) / img_height)
            
            # 格式化输出：序号 中心x坐标 中心y坐标 宽度 高度
            output_line = f"{image_id} {x_center:.6f} {y_center:.6f} {w:.6f} {h:.6f}"
            
            print(f"  检测结果 - 类别: {int(cls_id)}, 置信度: {conf:.3f}")
            print(f"  YOLOv8格式: {x_center:.6f} {y_center:.6f} {w:.6f} {h:.6f}")
            
        else:
            # 如果没有检测到任何对象，输出空行或默认值
            output_line = f"{image_id} 0.000000 0.000000 0.000000 0.000000"
            print(f"  未检测到对象")
        
        # 保存结果到labels文件夹中的txt文件
        output_filename = f"{base_name}.txt"
        output_path = os.path.join(labels_folder, output_filename)
        
        with open(output_path, 'w', encoding='utf-8') as f:
            f.write(output_line + '\n')
        
        print(f"  结果已保存到: {output_path}")
        return True
        
    except Exception as e:
        print(f"处理图片时出错: {e}")
        return False

def print_final_statistics(total_processed, success_count, failed_files, folder_stats):
    print("\n" + "="*60)
    print("批量处理完成！最终统计结果:")
    print("="*60)
    
    # 总体统计
    overall_success_rate = (success_count / total_processed * 100) if total_processed > 0 else 0
    print(f"总体结果: {success_count}/{total_processed} 成功")
    print(f"总体成功率: {overall_success_rate:.2f}%")
    
    # 各文件夹详细统计
    print("\n各文件夹详细统计:")
    print("-" * 40)
    for folder, stats in folder_stats.items():
        print(f"{folder}:")
        print(f"  总数: {stats['total']}")
        print(f"  成功: {stats['success']}")
        print(f"  失败: {len(stats['failed'])}")
        print(f"  成功率: {stats['success_rate']:.2f}%")
        if stats['failed']:
            print(f"  失败文件: {', '.join(stats['failed'])}")
        print()
    
    # 失败文件汇总
    if failed_files:
        print("失败文件汇总:")
        print("-" * 40)
        for i, failed_file in enumerate(failed_files, 1):
            print(f"{i}. {failed_file}")
    else:
        print("🎉 所有文件都处理成功！")
    
    print("\n" + "="*60)

def main():
    # 配置参数
    model_path = 'runs/detect/train27/weights/best.pt'  # 模型路径
    base_directory = './weidong'  # 基础目录，包含test、train、valid文件夹
    
    # 检查模型文件是否存在
    if not os.path.exists(model_path):
        print(f"模型文件不存在: {model_path}")
        print("请确保模型文件路径正确")
        return
    
    print(f"使用模型: {model_path}")
    print(f"基础目录: {base_directory}")
    print("开始批量处理...")
    
    try:
        # 批量处理图片
        process_images_in_folder(model_path, base_directory)
        
    except Exception as e:
        print(f"处理过程中出现错误: {e}")

if __name__ == "__main__":
    main()