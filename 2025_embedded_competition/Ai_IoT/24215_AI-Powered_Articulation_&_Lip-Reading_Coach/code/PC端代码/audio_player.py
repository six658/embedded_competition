import tkinter as tk
from tkinter import ttk
import pygame
import threading
import time
import os

class AudioPlayer(tk.Frame):
    def __init__(self, master, audio_dir, theme_colors, *args, **kwargs):
        super().__init__(master, *args, **kwargs)
        self.audio_dir = audio_dir
        self.theme = theme_colors
        self.audio_file = self._get_single_audio_file()
        self.is_playing = False
        self.length = 0
        self.current_time = 0
        self._timer = None
        self._stop_event = threading.Event()
        self._setup_ui()
        pygame.mixer.init()
        if self.audio_file:
            self._load_audio(self.audio_file)
        else:
            self.play_button.config(state=tk.DISABLED)

    def _get_single_audio_file(self):
        if not os.path.isdir(self.audio_dir):
            return None
        files = [f for f in os.listdir(self.audio_dir) if f.lower().endswith('.wav')]
        if len(files) == 1:
            return files[0]
        return None

    def _setup_ui(self):
        self.configure(bg=self.theme["bg_light"], highlightbackground=self.theme["border"], highlightthickness=1)
        self.play_button = tk.Button(self, text="▶", command=self.toggle_play, bg=self.theme["primary_blue"], fg=self.theme["font_light"], font=("Microsoft YaHei UI", 16, "bold"), relief=tk.FLAT, activebackground=self.theme["bg_dark"], activeforeground=self.theme["font_light"])
        self.play_button.pack(pady=(50, 10))
        self.progress = ttk.Progressbar(self, orient="horizontal", length=220, mode="determinate")
        self.progress.pack(pady=10, padx=10, fill="x")
        self.time_label = tk.Label(self, text="00:00 / 00:00", bg=self.theme["bg_light"], fg=self.theme["font_light"], font=("Microsoft YaHei UI", 10))
        self.time_label.pack(pady=5)
        if not self.audio_file:
            self.time_label.config(text="未检测到音频文件")
            self.play_button.config(state=tk.DISABLED)

    def refresh_audio(self):
        self.is_playing = False
        self.play_button.config(text="▶")
        self._stop_event.set()
        self.audio_file = self._get_single_audio_file()
        if self.audio_file:
            self._load_audio(self.audio_file)
            self.play_button.config(state=tk.NORMAL)
        else:
            self.time_label.config(text="未检测到音频文件")
            self.play_button.config(state=tk.DISABLED)
            self.progress["value"] = 0
            self.length = 0
            self.current_time = 0

    def _load_audio(self, filename):
        path = os.path.join(self.audio_dir, filename)
        if os.path.exists(path):
            try:
                pygame.mixer.music.load(path)
                import wave
                with wave.open(path, 'rb') as wf:
                    frames = wf.getnframes()
                    rate = wf.getframerate()
                    self.length = frames / float(rate)
            except Exception:
                self.length = 0
                self.time_label.config(text="该文件不支持播放")
                self.play_button.config(state=tk.DISABLED)
                return
            self.progress["maximum"] = self.length
            self._update_time_label()
            self.current_time = 0
            self.play_button.config(state=tk.NORMAL)

    def toggle_play(self):
        if not self.is_playing:
            self.play()
        else:
            self.pause()

    def play(self):
        if not self.is_playing and self.audio_file:
            path = os.path.join(self.audio_dir, self.audio_file)
            try:
                pygame.mixer.music.load(path)
                pygame.mixer.music.play(start=self.current_time)
            except Exception:
                self.time_label.config(text="该文件不支持播放")
                self.play_button.config(state=tk.DISABLED)
                return
            self.is_playing = True
            self.play_button.config(text="⏸")
            self._stop_event.clear()
            self._timer = threading.Thread(target=self._update_progress)
            self._timer.daemon = True
            self._timer.start()

    def pause(self):
        if self.is_playing:
            pygame.mixer.music.pause()
            self.is_playing = False
            self.play_button.config(text="▶")
            self._stop_event.set()

    def _update_progress(self):
        while self.is_playing and not self._stop_event.is_set():
            pos = pygame.mixer.music.get_pos() / 1000.0
            self.current_time = min(pos, self.length)
            self.progress["value"] = self.current_time
            self._update_time_label()
            if self.current_time >= self.length:
                self.is_playing = False
                self.play_button.config(text="▶")
                break
            time.sleep(0.2)

    def _update_time_label(self):
        def format_time(t):
            m, s = divmod(int(t), 60)
            return f"{m:02d}:{s:02d}"
        self.time_label.config(text=f"{format_time(self.current_time)} / {format_time(self.length)}")

    def stop(self):
        pygame.mixer.music.stop()
        self.is_playing = False
        self.current_time = 0
        self.progress["value"] = 0
        self.play_button.config(text="▶")
        self._update_time_label()
        self._stop_event.set()
