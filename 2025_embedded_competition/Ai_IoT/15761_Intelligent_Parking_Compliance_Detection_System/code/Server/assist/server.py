import base64
import os
from flask import Flask, request, jsonify
from datetime import datetime
import logging
import sqlite3
from generate_copy import main as prase_image
from threading import Thread
from trypca import pca_main as prase_pca
from PIL import Image
from io import BytesIO
from PIL import UnidentifiedImageError
import json

import asyncio
import websockets
import base64
import json
import numpy as np
import open3d as o3d
from PIL import Image
import io
import threading

'''
flask server初始化相关
'''
app = Flask(__name__)
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

# 确保上传目录存在
UPLOAD_FOLDER = 'uploads'
if not os.path.exists(UPLOAD_FOLDER):
    os.makedirs(UPLOAD_FOLDER)




# 初始化数据库
def init_db():
    """初始化SQLite数据库，创建存储图片处理结果的表"""
    conn = sqlite3.connect('image_process.db')
    c = conn.cursor()
    c.execute('''
        CREATE TABLE IF NOT EXISTS image_results
        (filename TEXT PRIMARY KEY, 
         status TEXT,
         degree REAL,
         created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP)
    ''')
    conn.commit()
    conn.close()

# 初始化数据库
init_db()

@app.route('/')
def home():
    return "Hello World!"

# 上传图片接口
# 接收JSON格式的Base64编码图片数据，处理后保存到服务器，并异步执行图像处理任务
@app.route('/upload', methods=['POST'])
def upload_image():
    global output_path
    try:
        data = request.json
        if not data or 'image' not in data:
            return jsonify({'error': '没有找到图片数据'}), 400
        
        base64_data = data['image']
        if ',' in base64_data:
            base64_data = base64_data.split(',')[1]
        image_data = base64.b64decode(base64_data)

        img = Image.open(BytesIO(image_data))
        exif_data = img.info.get('exif', None)
        print(f"原图模式: {img.mode}")
        print(f"原图大小: {img.size}")

        max_size = (1024,1024)
        img.thumbnail(max_size, Image.Resampling.LANCZOS)
        print(f"压缩后图像大小: {img.size}")

        img_buffer = BytesIO()
        if img.format == "JPEG" and exif_data:
            img.save(img_buffer, format="JPEG", quality=85, exif=exif_data)
        else:
            img.save(img_buffer, format="JPEG", quality=85)

        img_bytes = img_buffer.getvalue()
        filename = f"image_{datetime.now().strftime('%Y%m%d_%H%M%S')}.jpg"
        filepath = os.path.join(UPLOAD_FOLDER, filename)
        with open(filepath, 'wb') as f:
            f.write(img_bytes)
        output_path=f"demo_out/{filename}"
            

        conn = sqlite3.connect('image_process.db')
        c = conn.cursor()
        c.execute('INSERT INTO image_results (filename, status) VALUES (?, ?)', 
                  (filename, 'processing'))
        conn.commit()
        conn.close()

        # 放到 try 中的末尾，异步执行
        def process_image_task():
            global output_path
            try:
                logger.info(f"开始处理图片: {filename}")

                '''核心处理逻辑'''

                mask_num = prase_image(image_path=filepath, output_path=output_path)# 获取掩膜
                degrees = prase_pca(file=filename,mask_num=mask_num) # 获取角度list
                '''核心处理逻辑'''

                # 将处理结果存入数据库
                conn = sqlite3.connect('image_process.db')
                c = conn.cursor()
                degrees_str = json.dumps(degrees)  # 将 list 转成字符串 "[1.2, 3.4, ...]"，因为SQLite 不支持直接存储 list
                c.execute('UPDATE image_results SET status = ?, degree = ? WHERE filename = ?', 
                         ('completed', degrees_str, filename))
                if degrees_str is None:
                    c.execute('UPDATE image_results SET status = ? WHERE filename = ?', ('error', filename))
                else:
                    c.execute('UPDATE image_results SET status = ?, degree = ? WHERE filename = ?', ('completed', degrees_str, filename))
                conn.commit()
                conn.close()
                logger.info(f"图片处理完成: {filename}")
            except Exception as e:
                logger.error(f"处理图片时出错: {e}")
                conn = sqlite3.connect('image_process.db')
                c = conn.cursor()
                c.execute('UPDATE image_results SET status = ? WHERE filename = ?', ('error', filename))
                conn.commit()
                conn.close()

        # 启动异步处理线程
        Thread(target=process_image_task).start()

        # 返回响应
        return jsonify({
            'message': 'success upload image',
            'filename': filename
        }), 200

    except UnidentifiedImageError:
        return jsonify({'error': '无法识别图像格式'}), 400
    except Exception as e:
        return jsonify({'error': f'处理失败: {str(e)}'}), 500


# 获取处理状态接口
@app.route('/status/<filename>', methods=['GET'])
def get_status(filename):
    global output_path
    try:
        # 从数据库中查询处理状态
        conn = sqlite3.connect('image_process.db')
        c = conn.cursor()
        c.execute('SELECT status, degree FROM image_results WHERE filename = ?', (filename,))
        result = c.fetchone()
        conn.close()
        
        if result is None:
            return jsonify({'error': '找不到该文件的处理记录'}), 404
        status, degree = result
        response = {
            'status': status,
            'filename': filename
        }


        if status == 'completed':
            #response['degree'] = degree
            try:
                # 将字符串解析为 list
                response['degree'] = json.loads(degree)
            except (json.JSONDecodeError, TypeError):
                # 如果解析失败，返回原始值或错误信息
                response['degree'] = None
        return jsonify(response)
        
    except Exception as e:
        return jsonify({'error': str(e)}), 500

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=11470,debug=False)  # 指定端口