import cv2
import tkinter as tk
from PIL import Image, ImageTk
source_face='E:/system/desktop/qiansai/resource/video_final/video_encode.mp4'# 输入视频的路径
source_lip='E:/system/desktop/qiansai/resource/video_final/video_lip.mp4'# 输出嘴唇视频的路径
class VideoPlayer:
    def __init__(self, master,frame,source):
        self.master = master
        self.cap = None
        self.playing = False
        self.img_tk = None
        self.source=source
        self.frame=frame
        self.canvas = self.create_canvas_on_frame(self.frame, 0.25, 0.3, 0.45, 0.6)
        # 创建Canvas用于显示视频帧

    def play(self):
        if not self.playing:
            self.playing = True
            self.cap = cv2.VideoCapture(self.source)
            self.update_frame()

    def update_frame(self):

        if self.cap.isOpened() and self.playing:
            self.frame.update_idletasks()
            ret, frame = self.cap.read()
            if ret:
                frame = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
                frame=cv2.resize(frame,(int(self.frame.winfo_width()*0.45),int(self.frame.winfo_height()*0.6)))
                img = Image.fromarray(frame)
                img_tk = ImageTk.PhotoImage(image=img)
                self.img_tk = img_tk
                self.canvas.create_image(0, 0, anchor=tk.NW, image=self.img_tk)
                self.master.after(60, self.update_frame)
            else:
                self.stop()

    def stop(self):
        self.playing = False
        if self.cap:
            self.cap.release()
        if self.img_tk:
            self.canvas.delete(self.img_tk)
        self.img_tk = None


    def create_canvas_on_frame(self,frame, relx, rely, relwidth, relheight):
        # 获取Frame的尺寸
        frame_width = frame.winfo_width()
        frame_height = frame.winfo_height()
        # 计算Canvas的实际尺寸和位置
        canvas_width = int(relwidth * frame_width)
        canvas_height = int(relheight * frame_height)
        canvas_x = int(relx * frame_width-canvas_width//2)
        canvas_y = int(rely * frame_height-canvas_height//2)
        # 创建Canvas并放置到Frame中
        canvas = tk.Canvas(frame)
        canvas.place(x=canvas_x, y=canvas_y, width=canvas_width, height=canvas_height)

        return canvas
