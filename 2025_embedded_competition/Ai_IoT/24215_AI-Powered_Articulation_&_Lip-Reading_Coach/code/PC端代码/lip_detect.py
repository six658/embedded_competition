import threading
import time
import cv2
import socket
import numpy as np
import os
import shutil
import pyttsx3
import subprocess
import requests as rq
from tkinter import ttk
from gtts import gTTS
# from sound import sound_play
import io
from pydub import AudioSegment
from playsound import playsound
import requests
import re
class ProgramRunner_detect:
    def __init__(self, app_controller):
        self.app_controller = app_controller
        self.thread = None
        self.running = False
        self.event=threading.Event()
        self.text=None

    def start(self):
        if self.running==False:
            self.event.clear()
            self.running = True
            self.thread = threading.Thread(target=self.run)
            self.thread.start()

        else:
            self.app_controller.update_text("正在识别!")

    def run(self):
        while not self.event.is_set():
            self.app_controller.update_text("识别开始!")
            # 调用本地 test.py 脚本
            try:
                process = subprocess.run(['python', 'test.py'], capture_output=True, text=True, timeout=600)
                output = process.stdout
                error = process.stderr
                if output:
                    self.app_controller.update_text('识别结果输出：\n' + output)
                    # 只提取一次[成功] 成功提取到 '内容1': "xxx" 里的内容
                    recog_text = None
                    for line in output.splitlines():
                        match = re.search(r"\[成功\] 成功提取到 '内容1': \"(.+?)\"", line)
                        if match:
                            recog_text = match.group(1)
                            break
                    if recog_text:
                        self.app_controller.update_recognition_text(recog_text)
                if error:
                    self.app_controller.update_text('脚本错误输出：\n' + error)
            except Exception as e:
                self.app_controller.update_text(f"本地识别脚本执行失败: {e}")
            # 自动刷新音频播放器并播放
            if hasattr(self.app_controller, 'audio_player'):
                self.app_controller.audio_player.refresh_audio()
                # 自动播放一次音频
                if self.app_controller.audio_player.audio_file:
                    self.app_controller.audio_player.play()
            self.stop()

    def stop(self):
        if self.thread is not None and self.thread.is_alive():
            self.event.set() # 等待线程安全退出
        self.thread = None  # 重置线程引用
        self.running = False
        self.app_controller.update_text("录制结束")



