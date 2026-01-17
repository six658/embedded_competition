from tkinter import messagebox
from program_runner import ProgramRunner
from video_player import VideoPlayer
from text_display import TextDisplay
import tkinter as tk
from programe_runner_test import ProgramRunner_test
from lip_detect import ProgramRunner_detect
from tkinter.font import Font
from tkinter import ttk
from audio_player import AudioPlayer
import os

source_lip='E:/system/desktop/qiansai/resource/video_final/video_encode.mp4'#脸部视频
source_lip2='E:/system/desktop/qiansai/resource/video_final/video_lip.mp4'#唇部特征点视频

class AppController():
    def __init__(self, root):# 主题色彩定义和窗口背景设置、创建功能模块实例、布局多个frame、创建各类按钮、标签、文本框并绑定功能函数
        self.root = root
        
        self.COLORS = {
            "bg_dark": "#2c3e50",
            "bg_light": "#34495e",
            "primary_blue": "#3498db",
            "font_light": "#ecf0f1",
            "font_dark": "#bdc3c7",
            "border": "#7f8c8d"
        }
        self.root.configure(bg=self.COLORS["bg_dark"])

        #使得其他文件可以引用這個AppController中的函数可能用来更新文本框
        self.program_runner = ProgramRunner(self)
        self.program_runner_test=ProgramRunner_test(self)
        self.text_display = TextDisplay(self.root)
        self.detect=ProgramRunner_detect(self)
        
        # 按鈕區域
        self.frame1 = self.create_frame1(self.root, 'white', 0.85, 0.525, 0.28, 0.80)
        self.frame2 = self.create_frame(self.root, 'white', 0.34, 0.525, 0.65, 0.95)
        self.frame3 = self.create_frame(self.root, 'white', 0.5, 0.025, 1, 0.05)
        
        self.text_widget = self.create_text_widget(self.frame2, 0.5, 0.8, 0.96, 0.3)
        
        self.t=self.create_label_title(self.frame3,'国际化聋人发音唇语矫正系统 AI-Powered Articulation & Lip-Reading Coach',0.5,0.5,1,1)
        self.title=self.create_label_title(self.frame1,'功能  function',0.5,0.12,0.9,0.17)
        self.label1=self.create_label_labels(self.frame1,'💻   系统测试  system testing',0.5,0.3-0.03,0.9,0.091)
        self.bottom1 = self.create_button(self.frame1,0.5, 0.4-0.03, 0.8, 0.07, "开始  start")
        self.bottom1.config(command=self.start_program_test)
        self.bottom2 = self.create_button(self.frame1, 0.5, 0.48-0.03, 0.8, 0.07, "停止  stop")
        self.bottom2.config(command=self.stop_program_test)
        self.label2=self.create_label_labels(self.frame1,'📷  视频录制  Video recording ',0.5,0.58-0.03,0.9,0.091)
        self.bottom3 = self.create_button(self.frame1, 0.5, 0.68-0.03, 0.8, 0.07, "开始  start")
        self.bottom3.config(command=self.start_program)
        self.bottom4 = self.create_button(self.frame1, 0.5, 0.76-0.03, 0.8, 0.07, "停止  stop")
        self.bottom4.config(command=self.stop_program)
        self.labels3=self.create_label_labels(self.frame1,'👄  唇部反馈  lip lancet reviewing',0.5,0.86-0.03,0.9,0.091)
        self.bottom7 = self.create_button(self.frame1, 0.5, 0.94-0.015, 0.8, 0.07, "唇部视频  video of lip")
        self.bottom7.config(command=self.play_video_lip2)
        
        self.play_video_lip= VideoPlayer(self.root, self.frame2,source_lip)
        self.video_player_lip2 = VideoPlayer(self.root, self.frame2,source_lip2)

        self.audio_frame = tk.Frame(self.frame2, bg=self.COLORS["bg_light"], relief='solid', borderwidth=1)
        self.audio_frame.config(highlightbackground=self.COLORS["border"], highlightthickness=1)
        self.frame2.update_idletasks()
        f2_width = self.frame2.winfo_width()
        f2_height = self.frame2.winfo_height()
        audio_width = int(0.45 * f2_width)
        audio_height = int(0.6 * f2_height)
        audio_x = int(0.75 * f2_width - audio_width // 2)
        audio_y = int(0.3 * f2_height - audio_height // 2)
        self.audio_frame.place(x=audio_x, y=audio_y, width=audio_width, height=audio_height)
        # 指定本地音频目录路径，自动检测所有wav文件
        audio_dir = r"E:\system\desktop\qiansai\resource\audio_output"
        self.audio_player = AudioPlayer(self.audio_frame, audio_dir, self.COLORS)
        self.audio_player.pack(expand=True, fill="both")

        #识别结果显示区域
        self.recognition_label = tk.Label(
            self.audio_frame,
            text="识别结果将在此显示\nRecognition Result will be displayed here",
            bg=self.audio_frame['bg'],
            fg=self.COLORS["primary_blue"],
            font=("Microsoft YaHei UI", 15, "bold"),
            justify="center"
        )
        self.recognition_label.pack(pady=(150, 150))
        label1 = tk.Label(self.frame2, text="视频 Video", fg="#666666", bg="white", font=("Microsoft YaHei UI", 16, "bold"))
        label1.place(x=240, y=5)
        label2 = tk.Label(self.audio_frame, text="语音播放 Audio Playback", fg="#666666",  bg=self.audio_frame['bg'], font=("Microsoft YaHei UI", 16, "bold"))
        label2.place(x=140, y=5)
        label3 = tk.Label(self.audio_frame, text="识别结果 Recognition Result", fg="#666666",  bg=self.recognition_label['bg'], font=("Microsoft YaHei UI", 16, "bold"))
        label3.place(x=120, y=320)

    # 創建文本框
    def start_program_test(self):
        self.program_runner_test.start()
        
    def stop_program_test(self):
        self.program_runner_test.stop()
        
    def start_program(self):
        # 视频录制开始时，清空音频目录下所有wav文件
        audio_dir = r"E:\system\desktop\qiansai\resource\audio"
        for f in os.listdir(audio_dir):
            if f.lower().endswith('.wav'):
                try:
                    os.remove(os.path.join(audio_dir, f))
                except Exception:
                    pass
        # 刷新音频播放器状态
        if hasattr(self, 'audio_player'):
            self.audio_player.refresh_audio()
        self.program_runner.start()
        import subprocess
        import sys
        self._main_sound_proc = subprocess.Popen(
            [sys.executable, "main_sound.py"],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            bufsize=1,
            universal_newlines=True
        )

    def stop_program(self):
        self.program_runner.stop()
        try:
            if hasattr(self, '_main_sound_proc') and self._main_sound_proc.poll() is None:
                self._main_sound_proc.stdin.write('1\n')
                self._main_sound_proc.stdin.flush()
        except Exception as e:
            print(f"向main_sound.py发送命令失败: {e}")
        if hasattr(self, 'detect'):
            self.detect.start()

    def update_text(self, message):
        self.text_widget.config(state=tk.NORMAL)
        self.text_widget.insert(tk.END, message + "\n")
        self.text_widget.config(state=tk.DISABLED)

    def play_video_lip(self):
        self.play_video_lip.play()
        
    def play_video_lip2(self):
        self.video_player_lip2.play()

    def create_frame(self,master, bg, x_center_ratio, y_center_ratio, width_ratio, height_ratio):
        master.update_idletasks()
        master_width = master.winfo_width()
        master_height = master.winfo_height()
        frame_width = int(master_width * width_ratio)
        frame_height = int(master_height * height_ratio)
        x_center = int(master_width * x_center_ratio)
        y_center = int(master_height * y_center_ratio)
        frame_x = x_center - frame_width // 2
        frame_y = y_center - frame_height // 2
        
        frame = tk.Frame(master, bg=self.COLORS["bg_light"], relief='solid', borderwidth=1)
        frame.config(highlightbackground=self.COLORS["border"], highlightthickness=1)
        
        frame.place(x=frame_x, y=frame_y, width=frame_width, height=frame_height)
        return frame

    def create_frame1(self,master, bg, x_center_ratio, y_center_ratio, width_ratio, height_ratio):
        master.update_idletasks()
        master_width = master.winfo_width()
        master_height = master.winfo_height()
        frame_width = int(master_width * width_ratio)
        frame_height = int(master_height * height_ratio)
        x_center = int(master_width * x_center_ratio)
        y_center = int(master_height * y_center_ratio)
        frame_x = x_center - frame_width // 2
        frame_y = y_center - frame_height // 2
        
        frame = tk.Frame(master, bg=self.COLORS["bg_light"], relief='solid', borderwidth=1)
        frame.config(highlightbackground=self.COLORS["border"], highlightthickness=1)
        
        frame.place(x=frame_x, y=frame_y, width=frame_width, height=frame_height)
        return frame

    def create_button(self,frame, relx, rely, relwidth, relheight, text):
        frame_width = frame.winfo_width()
        frame_height = frame.winfo_height()
        button_width = int(relwidth * frame_width)
        button_height = int(relheight * frame_height)
        button_x = int(relx * frame_width) - button_width // 2
        button_y = int(rely * frame_height) - button_height // 2
        
        custom_font = ("Microsoft YaHei UI", 11, "bold")
        button = tk.Button(
            frame,
            text=text,
            bg=self.COLORS["primary_blue"],
            fg=self.COLORS["font_light"],
            font=custom_font,
            relief=tk.FLAT,
            activebackground=self.COLORS["bg_dark"],
            activeforeground=self.COLORS["font_light"]
        )
        button.place(x=button_x, y=button_y,width=button_width, height=button_height)
        return button

    def create_label_labels(self,frame, text, x_ratio, y_ratio, width_ratio, height_ratio):
        frame.master.update_idletasks()
        frame_width = frame.winfo_width()
        frame_height = frame.winfo_height()
        label_width = int(frame_width * width_ratio)
        label_height = int(frame_height * height_ratio)
        frame.master.update_idletasks()
        
        custom_font = Font(family="Microsoft YaHei UI", size=14, weight="bold")
        label = tk.Label(frame, text=text,bg=self.COLORS["bg_light"],
            fg=self.COLORS["font_light"],
            font=custom_font,
            relief=tk.SOLID,
            borderwidth=0,
            highlightbackground=self.COLORS['border'],
            highlightthickness=1,
            anchor="center",
            padx=10
        )
        frame.master.update_idletasks()
        label.place(relx=x_ratio, rely=y_ratio, anchor='center', width=label_width, height=label_height)
        return label

    def create_label_title(self,frame, text, x_ratio, y_ratio, width_ratio, height_ratio):
        frame.master.update_idletasks()
        frame_width = frame.winfo_width()
        frame_height = frame.winfo_height()
        label_width = int(frame_width * width_ratio)
        label_height = int(frame_height * height_ratio)
        frame.master.update_idletasks()
        
        custom_font = ("Microsoft YaHei", 18, "bold")
        label = tk.Label(frame, text=text,
                         bg=self.COLORS["bg_dark"],
                         fg=self.COLORS["font_light"],
                         font=custom_font )
        frame.master.update_idletasks()
        label.place(relx=x_ratio, rely=y_ratio,anchor='center',width=label_width,height=label_height)
        return label

    def create_label_title_little(self,frame, text, x_ratio, y_ratio, width_ratio, height_ratio):
        frame.master.update_idletasks()
        frame_width = frame.winfo_width()
        frame_height = frame.winfo_height()
        label_width = int(frame_width * width_ratio)
        label_height = int(frame_height * height_ratio)
        frame.master.update_idletasks()
        custom_font =Font (family="Helvetica", size=36, weight="bold")
        style = ttk.Style()
        style.configure("TB", font=custom_font, relief='flat', borderwidth=2)
        style.map("TB", background=[('hover', '#ecf0f1'), ('active', '#2980b9')])

        label = ttk.Label(frame, text=text, style="TButton", anchor="center")
        frame.master.update_idletasks()
        label.place(relx=x_ratio, rely=y_ratio, anchor='center', width=label_width, height=label_height)
        return label

    def on_focus_in(self, text_widget, placeholder_text):
        if text_widget.get('1.0', tk.END).strip() == placeholder_text:
            text_widget.delete('1.0', tk.END)
            text_widget.config(state=tk.NORMAL)

    def on_focus_out(self, text_widget, placeholder_text):
        if not text_widget.get('1.0', tk.END).strip():
            text_widget.insert(tk.END, placeholder_text)
            text_widget.config(state=tk.DISABLED)

    def create_text_widget(self, frame, relx, rely, relwidth, relheight, wrap='none'):
        frame.update_idletasks()
        frame_width = frame.winfo_width()
        frame_height = frame.winfo_height()
        text_width = int(relwidth * frame_width)
        text_height = int(relheight * frame_height)

        text_font = Font(family="Microsoft YaHei UI", size=12)
        text_widget = tk.Text(frame, wrap=wrap, relief="solid", 
                              bg=self.COLORS["bg_dark"],
                              fg=self.COLORS["font_light"],
                              font=text_font,
                              borderwidth=1,
                              highlightbackground=self.COLORS["border"],
                              insertbackground=self.COLORS["font_light"]
                             )

        scrollbar_y = tk.Scrollbar(frame, orient='vertical', command=text_widget.yview)
        text_widget['yscrollcommand'] = scrollbar_y.set

        scrollbar_x = tk.Scrollbar(frame, orient='horizontal', command=text_widget.xview)
        text_widget['xscrollcommand'] = scrollbar_x.set

        scrollbar_width = int(0.03 * frame_width)
        scrollbar_x_height = int(0.03 * frame_height)

        text_x = int(relx * frame_width) - int(relwidth * frame_width) // 2
        text_y = int(rely * frame_height) - int(relheight * frame_height) // 2
        text_widget.place(x=text_x, y=text_y, width=text_width, height=text_height)

        scrollbar_y.place(x=text_x + text_width - scrollbar_width, y=text_y, width=scrollbar_width, height=text_height)

        if not text_widget.get('1.0', tk.END).strip():
            text_widget.insert(tk.END, ' ')
            text_widget.config(state=tk.DISABLED)

        text_widget.bind('<FocusIn>', lambda e: self.on_focus_in(text_widget, ' '))
        text_widget.bind('<FocusOut>', lambda e: self.on_focus_out(text_widget, ' '))

        return text_widget

    def update_recognition_text(self, text):
        self.recognition_label.config(text=text)