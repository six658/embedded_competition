import threading
import time
import cv2
import socket
import numpy as np
import os
import shutil
import subprocess
import dlib
imwrite=r"E:\system\desktop\qiansai\resource\video"# 保存视频的文件夹
imwrite_lip=r"E:\system\desktop\qiansai\resource\video_lip"# 保存嘴唇视频的文件夹
class ProgramRunner:
    def __init__(self, app_controller):
        self.app_controller = app_controller
        self.thread = None
        self.running = False
        self.event=threading.Event()
        self.image_data=None
        self.image_progress=True
        self.i=0
        self.p=predictor = dlib.shape_predictor("shape_predictor_68_face_landmarks.dat")
        self.d=dlib.get_frontal_face_detector()
    def start(self):
        if self.running==False:
            self.event.clear()
            self.running = True
            self.thread = threading.Thread(target=self.run)
            self.thread.start()
        else:
            self.app_controller.update_text("正在录制!")

    def run(self):
        server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)

        # 绑定socket到一个可用的端口上
        server_address = ('192.168.200.1', 8888)
        server_socket.bind(server_address)
        self.app_controller.update_text("录制开始")
        # 监听连接
        server_socket.listen(1)
        for filename in os.listdir(imwrite):
            file_path = os.path.join(imwrite, filename)
            try:
                if os.path.isfile(file_path) or os.path.islink(file_path):
                    os.unlink(file_path)
                elif os.path.isdir(file_path):
                    shutil.rmtree(file_path)
            except Exception as e:
                print(f'无法删除 {file_path}：{e}')

        for filename in os.listdir(imwrite_lip):
            file_path = os.path.join(imwrite_lip, filename)
            try:
                if os.path.isfile(file_path) or os.path.islink(file_path):
                    os.unlink(file_path)
                elif os.path.isdir(file_path):
                    shutil.rmtree(file_path)
            except Exception as e:
                print(f'无法删除 {file_path}：{e}')

        while not self.event.is_set():
            # 接受客户端连接
            client_socket, client_address = server_socket.accept()
            if(self.i==0):
                self.app_controller.update_text("客户端已经连接!")
            # 接收一次消息
            # 接收图像数据流并解码
            self.image_data = b''
            while 1:
                data = client_socket.recv(1024)
                self.image_progress=False
                if not data:
                    self.image_progress = True
                    self.image_data=b''
                    break
                self.image_data += data
                if self.image_data.endswith(b'\xff\xd9'):
                    # 将接收到的数据流转换为图像
                    nparr = np.frombuffer(self.image_data, np.uint8)
                    image = cv2.imdecode(nparr, cv2.IMREAD_COLOR)
                    # 保存解码后的图像为JPEG文件
                    gray = image
                    cv2.imwrite(imwrite + '/' + str(self.i) + '.png', gray)
                    faces = self.d(gray)
                    for face in faces:
                        # 预测特征点
                        shape = self.p(image, face)

                        # 提取嘴唇关键点
                        mouth_parts = shape.parts()[48:68]

                        # 绘制嘴唇特征点
                        for part in mouth_parts:
                            cv2.circle(image, (part.x, part.y), 2, (0, 0, 255), 1)

                    # 遍历检测到的每个人脸
                    cv2.imwrite(imwrite_lip + '/' + str(self.i) + '.png', image)
                    cv2.namedWindow('video_image', cv2.WINDOW_NORMAL)
                    cv2.resizeWindow('video_image', 700, 500)
                    cv2.moveWindow("video_image", 500, 120)
                    # 保存解码后的图像为JPEG文件
                    # 显示解码后的图像
                    image_d = cv2.resize(image, (900, 550))
                    cv2.imshow('video_image', image_d
                               )
                    cv2.waitKey(1)
            self.i=self.i+1
            # 关闭客户端socket
        client_socket.close()
        cv2.destroyAllWindows()
        # 关闭服务器socket
        server_socket.close()


    def stop(self):
        if self.thread is not None and self.thread.is_alive():
            self.event.set() # 等待线程安全退出
            self.app_controller.update_text("录制结束")
            self.app_controller.update_text("开始生成视频!")
            img_path = r"E:\system\desktop\qiansai\resource\video"# 保存图片的文件夹
            input = r"E:\system\desktop\qiansai\resource\video_final\video.mp4"# 输入视频的路径
            output = r"E:\system\desktop\qiansai\resource\video_final\video_encode.mp4"# 输出视频的路径
            outputlip = r"E:\system\desktop\qiansai\resource\video_final\video_lip.mp4"# 输出嘴唇视频的路径
            self.image_data = b''
            self.image_progress = True
            self.i = -1

            #开始前首先删除上一次的视频
            for filename in os.listdir(r"E:\system\desktop\qiansai\resource\video_final"):# 删除上一次生成的视频文件夹
                file_path = os.path.join(r"E:\system\desktop\qiansai\resource\video_final", filename)# 删除上一次生成的视频文件夹
                try:
                    if os.path.isfile(file_path) or os.path.islink(file_path):
                        os.unlink(file_path)
                    elif os.path.isdir(file_path):
                        shutil.rmtree(file_path)
                except Exception as e:
                    print(f'无法删除 {file_path}：{e}')

            fourcc = cv2.VideoWriter_fourcc(*'mp4v')
            videoWrite = cv2.VideoWriter(
                input, fourcc, 24, (224, 224), True)
            # 读取这个文件夹中的每一张图片（按照顺序）然后组合成视频，帧率是每秒 24 帧
            for i in range(len(os.listdir(img_path))):
                filename = str(i + 1) + ".png"
                filename = os.path.join(img_path, filename)
                # print(filename)
                img = cv2.imread(filename)
                videoWrite.write(img)
            videoWrite.release()
            subprocess.call(['ffmpeg', '-i', input, '-c:v', 'libx264', output])

            videoWrite1= cv2.VideoWriter(
                outputlip, fourcc, 24, (224, 224), True)
            for i in range(len(os.listdir(imwrite_lip))):
                filename = str(i + 1) + ".png"
                filename = os.path.join(imwrite_lip, filename)
                img = cv2.imread(filename)
                videoWrite1.write(img)
            videoWrite.release()

        self.thread = None  # 重置线程引用
        self.running = False