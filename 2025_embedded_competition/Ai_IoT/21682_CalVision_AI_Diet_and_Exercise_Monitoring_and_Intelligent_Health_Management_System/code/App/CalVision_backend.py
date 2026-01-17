from email.mime import application
import requests
import json
from flask import Flask, request, make_response,json,render_template,jsonify,send_from_directory
from flask_sqlalchemy import SQLAlchemy
from signJWP import Sign_JWT
import os
import cv2
import numpy as np


app = Flask(__name__)

# 定义图片上传的目录
UPLOAD_IMAGE_FOLDER = 'uploads'
# 如果上传目录不存在，则创建该目录
if not os.path.exists(UPLOAD_IMAGE_FOLDER):
    os.makedirs(UPLOAD_IMAGE_FOLDER)
# 配置允许上传的文件类型
ALLOWED_EXTENSIONS = {'png', 'jpg', 'jpeg', 'gif','yuv'}
# 检查文件扩展名是否允许
def allowed_file(filename):
    return '.' in filename and filename.rsplit('.', 1)[1].lower() in ALLOWED_EXTENSIONS
@app.route('/imagePart')
def ImagePart():
    return render_template('DeepCareImage.html', os=os, allowed_file=allowed_file)
# 处理图片上传请求
@app.route('/upload', methods=['POST'])
def upload_file():
    # # 检查请求中是否包含文件
    # if 'file' not in request.files:
    #     return 'No file part', 400
    # file = request.files['file']
    # # 检查用户是否选择了文件
    # if file.filename == '':
    #     return 'No selected file', 400
    # # 检查文件扩展名是否允许
    # if file and allowed_file(file.filename):
    #     try:
    #         # 读取 YUV 文件内容
    #         yuv_data = file.read()
    #         width = 640
    #         height = 384
    #         # 计算 Y、U、V 分量的长度
    #         y_size = width * height
    #         uv_size = y_size // 4
    #         # 数据验证
    #         expected_size = y_size + 2 * uv_size
    #         if len(yuv_data) != expected_size:
    #             return jsonify({"error": f"Data length mismatch. Expected {expected_size}, got {len(yuv_data)}"}), 400
    #
    #         # 分离 Y、U、V 分量
    #         y = np.frombuffer(yuv_data[:y_size], dtype=np.uint8).reshape((height, width))
    #         u = np.frombuffer(yuv_data[y_size:y_size + uv_size], dtype=np.uint8).reshape((height // 2, width // 2))
    #         v = np.frombuffer(yuv_data[y_size + uv_size:], dtype=np.uint8).reshape((height // 2, width // 2))
    #         # 对 U、V 分量进行上采样
    #         u = cv2.resize(u, (width, height))
    #         v = cv2.resize(v, (width, height))
    #         # 合并 Y、U、V 分量
    #         yuv = np.dstack((y, u, v))
    #         # 将 YUV 图像转换为 RGB 图像
    #         rgb = cv2.cvtColor(yuv, cv2.COLOR_YUV2RGB)
    #         # 生成保存的文件名
    #         file_name = os.path.splitext(file.filename)[0] + '.png'
    #         save_path = os.path.join(UPLOAD_IMAGE_FOLDER, file_name)
    #         # 将 RGB 图像保存为 PNG 文件到指定目录
    #         cv2.imwrite(save_path, cv2.cvtColor(rgb, cv2.COLOR_RGB2BGR))
    #         return jsonify({"message": f"Conversion successful. File saved at {save_path}"}), 200
    #
    #     except Exception as e:
    #         return jsonify({"error": f"Conversion error: {str(e)}"}), 500
    # #     # 保存文件到上传目录
    # #     file.save(os.path.join(UPLOAD_IMAGE_FOLDER, file.filename))
    # #     return 'File uploaded successfully', 200
    # else:
    #     return 'Invalid file type', 400
    try:
        file = request.files['file']
        # 读取文件内容
        yuv_data = file.read()

        # 获取图像的宽度和高度（这里假设为 640x480，需根据实际情况修改）
        width = 640
        height = 384

        # 将 NV21 数据转换为 YUV 格式的数组
        yuv = np.frombuffer(yuv_data, dtype=np.uint8).reshape((height * 3 // 2, width))
        # 将 YUV 数据转换为 BGR 格式
        bgr = cv2.cvtColor(yuv, cv2.COLOR_YUV2BGR_NV21)

        # 生成保存的文件名
        file_name = os.path.splitext(file.filename)[0] + '.png'
        save_path = os.path.join(UPLOAD_IMAGE_FOLDER, file_name)

        # 保存为 PNG 文件
        cv2.imwrite(save_path, bgr)

        return jsonify({"message": f"switch success，file saved at {save_path}"})
    except Exception as e:
        return jsonify({"error": f"switch wrong: {str(e)}"}), 500
# 提供图片查看接口
@app.route('/uploads/<filename>')
def uploaded_file(filename):
    # 从上传目录中发送指定文件名的文件
    return send_from_directory(UPLOAD_IMAGE_FOLDER, filename)


class Config:
    """配置参数"""
    SQLALCHEMY_DATABASE_URI = 'mysql://root:Dark@127.0.0.1:3306/deepcaredb'
    SQLALCHEMY_TRACK_MODIFICATIONS = True
app.config.from_object(Config)
#SQLALchemy和app绑定
db = SQLAlchemy(app)
#激活应用上下文，方便一些操作。
app.app_context().push()



class User(db.Model):
    '''用户表'''
    __tablename__ = 'user'
    id = db.Column(db.Integer,primary_key=True)
    unid = db.Column(db.String(128),unique=True)
    phone_number = db.Column(db.Integer)
    password = db.Column(db.String(128))
class UserData(db.Model):
    '''用户数据'''
    __tablename__ = 'userdata'
    id = db.Column(db.Integer,primary_key=True)
    user_unid = db.Column(db.String(128),db.ForeignKey('user.unid'))
    stepcount = db.Column(db.Integer)
    calorie = db.Column(db.Integer)

@app.route('/verify_user',methods=['POST'])#账号验证
def user_verify():
    unid0 = request.get_json()
    # unid0 = { 'unid': 'aaa', 'password': 'bbbb'}
    # unid1 = User.query.get(1)
    unid1 = User.query.filter(User.unid == unid0["unid"]).all()
    print(type(unid0))
    print(unid0["unid"])
    print(unid1)
    if unid1:
        if unid1[0].password == unid0["password"]:
            return "登路成功"
        else:
            return "登录失败"
    else:
        return "用户不存在"



@app.route('/uploadData1',methods=['POST'])#上传步数
def upload_data1():
    stepcount0 = request.get_json()
    stepcount1 = UserData.query.get("aaa")
    stepcount1.stepcount = stepcount0["Total"]
    db.session.commit()
    return jsonify(stepcount1),201
@app.route('/uploadData2',methods=['POST'])#上传卡路里
def upload_data2():

    pass



TXT_DIR = 'txt_files'
@app.route('/displayFoodClass',methods=['GET'])#显示txt文件
def display_txt_files():
    all_contents = []
    # 检查目录是否存在
    if os.path.exists(TXT_DIR):
        # 遍历目录下的所有文件
        for filename in os.listdir(TXT_DIR):
            if filename.endswith('.txt'):
                file_path = os.path.join(TXT_DIR, filename)
                try:
                    # 以 UTF-8 编码打开文件并读取内容
                    with open(file_path, 'r', encoding='utf-8') as file:
                        content = file.read()
                        all_contents.append((filename, content))
                except UnicodeDecodeError:
                    # 处理编码问题
                    all_contents.append((filename, "Failed to decode file due to encoding issue."))
                except Exception as e:
                    # 处理其他读取错误
                    all_contents.append((filename, f"Error reading file: {str(e)}"))
    # 将文件内容列表传递给模板进行渲染
    return render_template('foodClassPart.html', contents=all_contents)
# 指定上传文件的目录
UPLOAD_TXT_FOLDER = 'txt_files'
# 确保上传目录存在
if not os.path.exists(UPLOAD_TXT_FOLDER):
    os.makedirs(UPLOAD_TXT_FOLDER)
@app.route('/uploadFoodClass',methods=['POST'])#上传txt文件
def upload_food_class():
    file = request.files['file']
    if file:
        # 检查文件扩展名是否为 .txt
        if file.filename.endswith('.txt'):
            # 构建文件保存的完整路径
            file_path = os.path.join(UPLOAD_TXT_FOLDER, file.filename)
            try:
                # 保存文件到指定目录
                file.save(file_path)
                return f'File {file.filename} uploaded successfully.'
            except Exception as e:
                return f'Error uploading file: {str(e)}'
        else:
            return 'Only TXT files are allowed.', 400
    return 'No file selected', 400


@app.route('/data1',methods=['POST'])#传输步数和卡路里数据给前端
def user_get_data():
    unid0 = request.get_json()
    unid1 = UserData.query.filter(UserData.user_unid == unid0["user_unid"]).all()
    data = {
        "your_stepcount": unid1[0].stepcount,
        "your_calorie": unid1[0].calorie
    }
    # res = make_response(json.dumps(data, ensure_ascii=False))
    # res.mimetype = 'application/json'
    res = jsonify(data)
    print(res)
    print(type(res))
    return res

@app.route('/aiDietitian',methods=['GET'])#coze的AI智能体部分
def ai_dietitian():
    BEARER_TOKEN = Sign_JWT()
    url = 'https://api.coze.cn/api/permission/oauth2/token'#这里写coze的获取访问令牌，通过JWT
    headers = {
        "Content-Type": "application/json",
        "Authorization": f"Bearer {BEARER_TOKEN}"
    }
    data = {
        "duration_seconds": 86399,
        "grant_type": "urn:ietf:params:oauth:grant-type:jwt-bearer"
    }
    response = requests.post(url, headers=headers, json=data)#这里是用json传递
    response1 = response.json()
    print(response)
    print(response1)
    # return response1
    if request.method == 'GET':
        return render_template('AiDietitian.html', data=response1['access_token'])



@app.errorhandler(Exception)#自定义404
def handle_404_error(err):
    date = {  #数据返回给前端
        'reason': err,
    }
    print(err)
    return render_template('404.html', date=date)

if __name__ == '__main__':
    # 清除所有表
    # db.drop_all()
    # 创建所有表
    db.create_all()
    app.run(debug=True,host='0.0.0.0',port=5000)