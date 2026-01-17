import os
import cv2
import subprocess
import requests as rq
import json
import socket


img_path=r"E:\system\desktop\qiansai\resource\video"
input='E:/system/desktop/qiansai/resource/video_final/video.mp4'
output='E:/system/desktop/qiansai/resource/video_final/video_encode.mp4'
img_nums = len(os.listdir(img_path))
fourcc = cv2.VideoWriter_fourcc(*'mp4v')

videoWrite = cv2.VideoWriter(
    input, fourcc, 24, (224,224),True)

# 读取这个文件夹中的每一张图片（按照顺序）然后组合成视频，帧率是每秒 24 帧
for i in range(len(os.listdir(img_path))):
    filename = str(i + 1) + ".png"
    filename = os.path.join(img_path, filename)
    # print(filename)
    img = cv2.imread(filename)
    videoWrite.write(img)
videoWrite.release()
subprocess.call(['ffmpeg', '-i', input, '-c:v', 'libx264', output])
