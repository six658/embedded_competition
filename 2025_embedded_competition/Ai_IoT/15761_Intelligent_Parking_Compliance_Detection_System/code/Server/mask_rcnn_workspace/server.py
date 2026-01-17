import os
import io
import base64
import json
import numpy as np
from PIL import Image
import flask
from flask import Flask, request, jsonify
from predict_server import predictor

app = Flask(__name__)

# 初始化预测器模型
model = None

def load_model():
    """加载模型，只需加载一次"""
    global model
    if model is None:
        print("加载模型中...")
        model = predictor()
        print("模型加载完成")
    return model

@app.route("/health", methods=["GET"])
def health():
    """健康检查接口"""
    return jsonify({"status": "ok"})

@app.route("/predict", methods=["POST"])
def predict():
    """
    接收图片并返回掩膜的接口
    请求格式: 
        - 可以是表单数据，包含图片文件
        - 可以是JSON，包含Base64编码的图片
    响应格式:
        - JSON，包含掩膜数据(Base64编码)和元数据
    """
    # 检查请求
    if not request.method == "POST":
        return jsonify({"error": "请求方法必须是POST"}), 400
    
    image = None
    
    # 处理表单请求中的文件
    if 'file' in request.files:
        file = request.files['file']
        if file.filename == '':
            return jsonify({"error": "没有选择文件"}), 400
        
        # 读取图片
        try:
            image_bytes = file.read()
            image = Image.open(io.BytesIO(image_bytes)).convert('RGB')
        except Exception as e:
            return jsonify({"error": f"图片处理错误: {str(e)}"}), 400
            
    # 处理JSON请求中的Base64图片
    elif request.is_json:
        data = request.get_json()
        if 'image' not in data:
            return jsonify({"error": "请求JSON中缺少'image'字段"}), 400
            
        # 解码Base64图片
        try:
            image_data = base64.b64decode(data['image'])
            image = Image.open(io.BytesIO(image_data)).convert('RGB')
        except Exception as e:
            return jsonify({"error": f"Base64图片解码错误: {str(e)}"}), 400
    else:
        return jsonify({"error": "请求必须包含文件或Base64编码的图片"}), 400
        
    if image is None:
        return jsonify({"error": "无法处理图片"}), 400
    
    # 加载模型并预测
    try:
        model = load_model()
        # 进行预测
        masks = model.predict(image)
        if masks is None or masks.shape[0] == 0:
            print("masks 为空，没有检测到任何目标")
            return jsonify({"error": "没有检测到任何目标"}), 400
        else:
            print("检测到目标数量：", masks.shape[0])
            # 准备返回数据
            results = []
            for i in range(masks.shape[0]):
                print(f"mask {i} shape: {masks[i].shape}")
                print(f"mask {i} dtype: {masks[i].dtype}")
                print(f"mask {i} max: {masks[i].max()}")

                # 0/1二值化后转换成uint8类型，获取每个掩膜
                threshold = 0.5
                mask = (masks[i] > threshold).astype(np.uint8)
                print(f"mask {i} max: {masks[i].max()}")
            
           
                # 压缩掩膜为RLE（Run-Length Encoding）格式
                mask_rle = {
                    "counts": base64.b64encode(np.packbits(mask.flatten(order='F'))).decode('utf-8'),
                    "size": mask.shape
                }
                
                results.append({
                    "mask_id": i,
                    "mask_rle": mask_rle
                })
            
            # results.append({
            #     "mask_id": i,
            #     "mask_base64": mask_base64,
            #     "height": mask.shape[0],
            #     "width": mask.shape[1]
            # })
        
        return jsonify({
            "status": "success",
            "count": len(results),
            "masks": results
        })
        
    except Exception as e:
        return jsonify({"error": f"预测过程发生错误: {str(e)}"}), 500

if __name__ == "__main__":
    # 在应用启动时加载模型
    load_model()
    
    # 启动Flask服务
    port = int(os.environ.get("PORT", 5000))
    app.run(host='0.0.0.0', port=port, debug=False)