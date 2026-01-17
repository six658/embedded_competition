#!/usr/bin/env python
# coding: utf-8

# In[ ]:

from urllib.parse import unquote
import cv2
import numpy as np
import os
from io import BytesIO
import json
import time
from flask import Flask, request
from flask import send_file
import base64
import re
from datetime import datetime
rev_flag=0
flag=0
app = Flask(__name__)


# # 人脸识别函数

# In[ ]:

def facer_view(img):
    isFace=0
    label="未检测到驾驶员"
    # 1. 初始化人脸识别器
    recognizer = cv2.face.LBPHFaceRecognizer_create()
    # 2. 加载训练好的模型和标签
    recognizer.read('train_model.xml')
    # 3. 定义人脸检测器
    face_cascade = cv2.CascadeClassifier(cv2.data.haarcascades + "haarcascade_frontalface_default.xml")
    
    # 5. 转换为灰度图像
    gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
    
    # 6. 检测人脸
    faces = face_cascade.detectMultiScale(img, scaleFactor=1.2, minNeighbors=5)

    # 7. 提取特征向量并进行人脸识别
    for (x, y, w, h) in faces:
        roi_gray = gray[y:y+h, x:x+w]
        # 对 ROI 区域进行人脸识别
        label, confidence = recognizer.predict(roi_gray)
        # 显示预测结果
        cv2.rectangle(img, (x, y), (x+w, y+h), (0, 0, 255), 2)
        cv2.putText(img,str(label), (x-5, y-5), cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 0, 255), 2)

    # 8. 显示处理结果

    cv2.imshow('Face Recognition',img) 

        # 9. 等待用户按键，退出程序
    cv2.waitKey(0)
    cv2.destroyAllWindows()
    return str(label)


# # 训练函数

# In[ ]:


# 存放训练样本图片的文件夹
faces_folder = 'faces'

# 定义一个函数来读取训练样本，并返回样本图片和对应的标签
def get_images_and_labels():
    c=0
    face_images = []
    labels = []
    # 遍历训练样本文件夹下的子文件夹，每个子文件夹中存放一类人的照片，并用其文件夹名作为此类人的标签
    for subdir, dirs, files in os.walk(faces_folder):
        for file in files:
            img_path = os.path.join(subdir, file)
            # 加载图片并转换为灰度图像
            img = cv2.imread(img_path, cv2.IMREAD_GRAYSCALE)
            # 检测人脸并将其裁剪为正方形
            face_cascade = cv2.CascadeClassifier(cv2.data.haarcascades + "haarcascade_frontalface_default.xml")
            faces = face_cascade.detectMultiScale(img, scaleFactor=1.2, minNeighbors=5)
            for (x, y, w, h) in faces:
                # 将人脸剪裁为正方形
                face_img = img[y:y+h, x:x+w]
                
                
#                 #查看人脸
#                 cv2.imwrite('E:\\notebook\\facer\\lmy\\'+str(c) + '.jpg',face_img) 
#                 c=c+1
                
                # 将剪裁后的人脸图片和标签加入列表
                face_images.append(face_img)
                labels.append(int(os.path.basename(subdir)))
    return face_images, labels

def facer_train():
    # 加载训练数据，并训练人脸识别器
    face_images, labels = get_images_and_labels()
    recognizer = cv2.face.LBPHFaceRecognizer_create()
    recognizer.train(face_images, np.array(labels))

    # 保存训练好的模型和标签
    recognizer.save('train_model.xml')
    print('Training complete!')


# 中文字符分割函数
def separate_chinese_and_chars(text):
    chinese_pattern = re.compile(r'[\u4e00-\u9fa5]+')
    chars_pattern = re.compile(r'[^\u4e00-\u9fa5]+')
    chinese = ''.join(re.findall(chinese_pattern, text))
    chars = ''.join(re.findall(chars_pattern, text))
    return chinese, chars








# # 录入接口

# In[ ]:


@app.route("/train", methods=["POST"])# 海思：发送50张照片，接收50次“AcceptOk“后停止发送
def type_train():
    global flag
    # 读取字符串
    data = request.get_data()
    # 解码字符串
    data=unquote(data)
    # 输出名字和图像字符串
    driver_name,data=separate_chinese_and_chars(data)
    # 创建人脸训练集
    if flag==0:
      os.mkdir("./facer/"+driver_name)
    # 解码图像数据流
    jpg_data = base64.b64decode(data)
    # 将字节数据读取为图像
    image = cv2.imdecode(np.frombuffer(jpg_data, np.uint8), cv2.IMREAD_COLOR)
    # 向训练集添加图片
    cv2.imwrite(str(flag)+".jpg", image)
    flag=flag+1
    if flag>50:
        flag=0
        facer_train()
        return "start train"
    return "AcceptOk"


# # 识别接口

# In[ ]:


@app.route("/dect", methods=["POST"])#人脸识别，返回驾驶员名字。海思：发送照片+车牌号，如果识别出了驾驶员，存图，存打卡记录
def type_view():
    # 读取字符串
    data = request.get_data()
    # 解码字符串
    data=unquote(data)
    # 输出名字和图像字符串
    mycar_id,data=separate_chinese_and_chars(data)
    jpg_data = base64.b64decode(data)
    # 将字节数据读取为图像
    img = cv2.imdecode(np.frombuffer(jpg_data, np.uint8), cv2.IMREAD_COLOR)
    img=cv2.resize(img, (480,648))
    # 输出驾驶员名字
    dr_name=facer_view(img)
    # 如果有驾驶员
    if dr_name!="未检测到驾驶员":
      cv2.imwrite(dr_name+".jpg", img)
      # 获取当前时间
      current_time = datetime.now()
      # 打开有人名的文件，添加打卡记录
      with open(str(mycar_id)+'.txt', 'a', encoding='utf-8') as f:
        f.write(str(dr_name) + str(current_time)+"\n")
    return dr_name


# # 消息读取接口

# In[ ]:


@app.route('/save_data', methods=['POST'])# 服务端：注册
def save_data():
    # 获取POST请求数据
    data = request.get_data()
    # 将新的数据追加到文件末尾
    data=unquote(data)
    with open('data.txt', 'a', encoding='utf-8') as f:
        f.write(data)
    # 返回成功响应
    return 'Saved data successfully'


# # 打卡读取接口

# In[ ]:


@app.route('/data_jilu', methods=['POST'])# 服务端：获取打卡信息
def save_data2():
    # 获取POST请求数据
    data = request.get_data()
    # 将新的数据追加到文件末尾
    data=unquote(data)
    try:
      file = open(data+".txt", "r")
      content = file.read()
      file.close()
      return content
    except IOError:
      return "没有打卡记录"



# # 图像读取接口

# In[ ]:

@app.route('/save_image', methods=['POST'])
def save_image():
    global rev_flag
    # 读取字符串
    data = request.get_data()
    # 解码字符串
    data=unquote(data)
    # 符号为零
    if(data=="开始\r\n"):
      rev_flag=1
      try:
        os.remove('img.txt')
      except OSError:
        # 处理删除文件时的异常
        print("文件删除失败")
    if(data=="结束\r\n"):
      rev_flag=2
    if(rev_flag==0):
      with open('img_fail.txt', 'a', encoding='utf-8') as f:
        f.write(data)
      return 'no accept 开始'
    if(rev_flag==1):
      with open('img.txt', 'a', encoding='utf-8') as f:
        f.write(data)
      return 'Saved string successfully'

    if(rev_flag==2):
      # 打开文件
      file = open('img.txt', 'r')
      # 读取文件内容
      data = file.read()
      # 关闭文件  
      file.close()
      # 删除文件
      os.remove('img.txt')
      driver_name,data=separate_chinese_and_chars(data)
      jpg_data = base64.b64decode(data)
      # 将字节数据读取为图像
      image = cv2.imdecode(np.frombuffer(jpg_data, np.uint8), cv2.IMREAD_COLOR)
      # 保存为JPEG图像
      cv2.imwrite(driver_name+".jpg", image)
      # 返回成功响应
      rev_flag=0
      return 'Saved image successfully'


# # 网页交互接口：数据接口

# In[ ]:


@app.route("/b", methods=["GET"])
def type_esp32():
    with open('data.txt', 'r') as file:
    # 读取文件内容
        file_content = file.read()
    # 存储文件内容
        file_string = str(file_content)
    #返回字符串
        return file_string
#    return "挖掘机!闽A23333!维修中!丁真!116,39!116.22,39.1;起重机!闽B22333!使用中!蔡徐坤!116.22,39.1!116.22,39.1"
    


# # 网页交互接口：图像接口

# In[ ]:


@app.route('/get_image', methods=['GET'])
def get_image():
    filename = request.args.get('filename')
    with open(f'./Sign_in/{filename}.jpg', 'rb') as f:
        file_contents = f.read()
    return send_file(BytesIO(file_contents), mimetype='image/jpeg')


# # 主函数

# In[ ]:


if __name__ == '__main__':
    app.run(host="0.0.0.0", port=9596)



