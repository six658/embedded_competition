import threading
import time
import cv2
import socket
import numpy as np
import os
import dlib
import numpy as np
import matplotlib
matplotlib.use('TkAgg')
import matplotlib.pyplot as plt
import cv2


class ProgramRunner_test:
    def __init__(self, app_controller):
        self.app_controller = app_controller
        self.thread = None
        self.running = False
        self.event=threading.Event()
        self.p= dlib.shape_predictor("shape_predictor_68_face_landmarks.dat")
        self.d=dlib.get_frontal_face_detector()
    def start(self):
        if self.running==False:
            self.event.clear()
            self.running = True
            self.thread = threading.Thread(target=self.run)
            self.thread.start()
        else:
            self.app_controller.update_text("测试正在进行!")


    def run(self):
        server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        # 绑定socket到一个可用的端口上
        server_address = ('192.168.200.1', 8888)
        server_socket.bind(server_address)
        self.app_controller.update_text(
            "请您确保摄像机能捕捉到你的正脸 please ensure that the camera can capture your face")
        server_socket.listen(1)
        i=0
        j=0
        while not self.event.is_set():
            # 接受客户端连接
            client_socket, client_address = server_socket.accept()
            if(i==0):
                self.app_controller.update_text("客户端已经连接!")
            # 接收图像数据流并解码
            image_data = b''
            while 1:
                data = client_socket.recv(1024)

                if not data:
                    break
                image_data += data

                if image_data.endswith(b'\xff\xd9'):
                    # 将接收到的数据流转换为图像
                    nparr = np.frombuffer(image_data, np.uint8)
                    image = cv2.imdecode(nparr, cv2.IMREAD_COLOR)
                    gray = cv2.cvtColor(image, cv2.COLOR_BGR2GRAY)
                    faces = self.d(gray)
                    # 遍历检测到的每个人脸
                    for face in faces:
                        # 预测特征点
                        shape = self.p(image, face)
                        # 提取嘴唇关键点
                        mouth_parts = shape.parts()[48:68]
                        # 绘制嘴唇特征点
                        for part in mouth_parts:
                            cv2.circle(image, (part.x, part.y), 2, (0, 0, 255), -1)
                    cv2.namedWindow('video_image', cv2.WINDOW_NORMAL)
                    cv2.resizeWindow('video_image', 700, 500)
                    cv2.moveWindow("video_image", 500, 120)
                    # 保存解码后的图像为JPEG文件
                    # 显示解码后的图像
                    image_d = cv2.resize(image, (900, 550))
                    cv2.imshow('video_image', image_d
                               )
                    cv2.waitKey(1)
                    # 显示标注图
                    # 更新数据图表
                    # 清空图像数据，准备接收下一张图片
                    image_data = b''
                    i=i+1
                j=j+1
        client_socket.close()
        cv2.destroyAllWindows()
        plt.close()
            # 关闭客户端socket
        # 关闭服务器socket
        server_socket.close()


    def stop(self):
        if self.thread is not None and self.thread.is_alive():
            self.app_controller.update_text("测试结束")
            self.event.set() # 等待线程安全退出
        self.thread = None  # 重置线程引用
        self.running = False
