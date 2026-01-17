import tkinter as tk
from tkinter import ttk, messagebox
import serial
import threading
import queue
import time
import re
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
from matplotlib.animation import FuncAnimation
from datetime import datetime
import os
import json

class WS63DataCollectionSystem:
    """WS63运动数据采集和训练系统"""
    
    def __init__(self):
        self.root = tk.Tk()
        self.root.title("WS63 Motion Data Collection & Training System")
        self.root.geometry("1400x900")
        
        # 串口设置
        self.port = 'com6'
        self.baudrate = 115200
        self.serial = None
        self.running = False
        self.recording = False
        
        # 数据存储
        self.data_queue = queue.Queue()
        self.current_motion_data = []
        self.current_label = 'idle'
        
        # 统一数据文件
        self.data_file = 'unified_motion_data.csv'
        self.labels_file = 'motion_labels.json'
        
        # 自定义标签
        self.custom_labels = self.load_labels()
        
        # 解析模式
        self.mo_pattern = re.compile(r'mo:([^,\s]+),([^,\s]+),([^,\s]+),([^,\s]+),([^,\s]+),([^,\s]+)')
        
        # 创建界面
        self.create_widgets()
        self.init_plots()
        
    def load_labels(self):
        """加载自定义标签"""
        if os.path.exists(self.labels_file):
            with open(self.labels_file, 'r') as f:
                return json.load(f)
        else:
            default_labels = ['idle', 'squat', 'situp', 'pushup', 'jumpingjack', 'lunge']
            self.save_labels(default_labels)
            return default_labels
    
    def save_labels(self, labels):
        """保存标签列表"""
        with open(self.labels_file, 'w') as f:
            json.dump(labels, f)
    
    def create_widgets(self):
        """创建界面组件"""
        # 主容器
        main_container = ttk.Frame(self.root)
        main_container.pack(fill=tk.BOTH, expand=True, padx=10, pady=5)
        
        # 左侧控制面板
        control_panel = ttk.Frame(main_container, width=350)
        control_panel.pack(side=tk.LEFT, fill=tk.Y, padx=(0, 10))
        control_panel.pack_propagate(False)
        
        # 连接控制
        conn_frame = ttk.LabelFrame(control_panel, text="Connection")
        conn_frame.pack(fill=tk.X, pady=(0, 10))
        
        ttk.Label(conn_frame, text="Port:").grid(row=0, column=0, padx=5, pady=5)
        self.port_var = tk.StringVar(value=self.port)
        port_entry = ttk.Entry(conn_frame, textvariable=self.port_var, width=10)
        port_entry.grid(row=0, column=1, padx=5, pady=5)
        
        self.connect_btn = ttk.Button(conn_frame, text="Connect", 
                                     command=self.toggle_connection, width=15)
        self.connect_btn.grid(row=0, column=2, padx=5, pady=5)
        
        # 标签管理
        label_frame = ttk.LabelFrame(control_panel, text="Label Management")
        label_frame.pack(fill=tk.X, pady=(0, 10))
        
        # 标签列表
        ttk.Label(label_frame, text="Motion Labels:").pack(padx=5, pady=5)
        
        self.label_listbox = tk.Listbox(label_frame, height=6)
        self.label_listbox.pack(fill=tk.X, padx=5, pady=5)
        self.update_label_list()
        
        # 添加新标签
        add_label_frame = ttk.Frame(label_frame)
        add_label_frame.pack(fill=tk.X, padx=5, pady=5)
        
        self.new_label_var = tk.StringVar()
        new_label_entry = ttk.Entry(add_label_frame, textvariable=self.new_label_var)
        new_label_entry.pack(side=tk.LEFT, fill=tk.X, expand=True)
        
        add_btn = ttk.Button(add_label_frame, text="Add", 
                            command=self.add_new_label, width=8)
        add_btn.pack(side=tk.RIGHT, padx=(5, 0))
        
        # 删除标签
        del_btn = ttk.Button(label_frame, text="Delete Selected", 
                            command=self.delete_label, width=20)
        del_btn.pack(padx=5, pady=5)
        
        # 数据采集
        collect_frame = ttk.LabelFrame(control_panel, text="Data Collection")
        collect_frame.pack(fill=tk.X, pady=(0, 10))
        
        ttk.Label(collect_frame, text="Select Label:").pack(padx=5, pady=5)
        
        self.motion_var = tk.StringVar(value=self.custom_labels[0])
        self.motion_combo = ttk.Combobox(collect_frame, textvariable=self.motion_var,
                                        values=self.custom_labels, width=25)
        self.motion_combo.pack(padx=5, pady=5)
        
        # 录制按钮
        self.record_btn = ttk.Button(collect_frame, text="Start Recording",
                                    command=self.toggle_recording, 
                                    state=tk.DISABLED, width=25)
        self.record_btn.pack(padx=5, pady=5)
        
        # 保存当前数据
        self.save_btn = ttk.Button(collect_frame, text="Save Current Data",
                                  command=self.save_current_data, 
                                  state=tk.DISABLED, width=25)
        self.save_btn.pack(padx=5, pady=5)
        
        # 状态显示
        status_frame = ttk.LabelFrame(control_panel, text="Status")
        status_frame.pack(fill=tk.X, pady=(0, 10))
        
        self.status_text = tk.Text(status_frame, height=8, width=40)
        self.status_text.pack(padx=5, pady=5)
        
        # 右侧图表和数据区域
        right_panel = ttk.Frame(main_container)
        right_panel.pack(side=tk.RIGHT, fill=tk.BOTH, expand=True)
        
        # 实时数据显示
        data_frame = ttk.LabelFrame(right_panel, text="Real-time Data")
        data_frame.pack(fill=tk.X, pady=(0, 10))
        
        self.data_text = tk.Text(data_frame, height=4, width=80)
        self.data_text.pack(padx=5, pady=5)
        
        # 图表区域
        self.plot_frame = ttk.Frame(right_panel)
        self.plot_frame.pack(fill=tk.BOTH, expand=True)
        
    def init_plots(self):
        """初始化图表"""
        self.fig, (self.ax1, self.ax2) = plt.subplots(2, 1, figsize=(10, 8))
        self.fig.tight_layout(pad=3.0)
        
        # 运动能量图 (只显示mo1, mo2, mo4)
        self.ax1.set_ylabel('Energy Level')
        self.ax1.set_title('Motion Energy (MO1, MO2, MO4)')
        self.ax1.set_ylim(-100, 100)
        self.ax1.grid(True, alpha=0.3)
        
        # 噪声水平图 (只显示mo5)
        self.ax2.set_ylabel('Noise Level')
        self.ax2.set_title('Noise Analysis (MO5)')
        self.ax2.set_ylim(100000, 500000)
        self.ax2.set_xlabel('Time (samples)')
        self.ax2.grid(True, alpha=0.3)
        
        # 嵌入到Tkinter
        self.canvas = FigureCanvasTkAgg(self.fig, master=self.plot_frame)
        self.canvas.get_tk_widget().pack(fill=tk.BOTH, expand=True)
        
        # 数据缓冲
        self.energy_buffer = []
        self.noise_buffer = []
        
        # 启动动画
        self.ani = FuncAnimation(self.fig, self.update_plots, interval=100)
    
    def update_label_list(self):
        """更新标签列表显示"""
        self.label_listbox.delete(0, tk.END)
        for label in self.custom_labels:
            self.label_listbox.insert(tk.END, label)
        
        # 更新下拉框
        if hasattr(self, 'motion_combo'):
            self.motion_combo['values'] = self.custom_labels
            if self.motion_var.get() not in self.custom_labels:
                self.motion_var.set(self.custom_labels[0])
    
    def add_new_label(self):
        """添加新标签"""
        new_label = self.new_label_var.get().strip()
        if new_label and new_label not in self.custom_labels:
            self.custom_labels.append(new_label)
            self.save_labels(self.custom_labels)
            self.update_label_list()
            self.new_label_var.set("")
            messagebox.showinfo("Success", f"Added label: {new_label}")
    
    def delete_label(self):
        """删除选中的标签"""
        selection = self.label_listbox.curselection()
        if selection:
            label = self.label_listbox.get(selection[0])
            if messagebox.askyesno("Confirm", f"Delete label '{label}'?"):
                self.custom_labels.remove(label)
                self.save_labels(self.custom_labels)
                self.update_label_list()
    
    def toggle_connection(self):
        """切换串口连接"""
        if self.serial is None:
            try:
                self.port = self.port_var.get()
                self.serial = serial.Serial(self.port, self.baudrate, timeout=0.1)
                self.connect_btn.config(text="Disconnect")
                self.record_btn.config(state=tk.NORMAL)
                self.save_btn.config(state=tk.NORMAL)
                
                # 启动读取线程
                self.running = True
                self.read_thread = threading.Thread(target=self.read_serial_data)
                self.read_thread.start()
                
                self.update_status("Connected to " + self.port)
                
            except Exception as e:
                messagebox.showerror("Connection Error", str(e))
        else:
            self.running = False
            if hasattr(self, 'read_thread'):
                self.read_thread.join()
            
            self.serial.close()
            self.serial = None
            self.connect_btn.config(text="Connect")
            self.record_btn.config(state=tk.DISABLED)
            self.save_btn.config(state=tk.DISABLED)
            self.update_status("Disconnected")
    
    def read_serial_data(self):
        """读取串口数据"""
        while self.running:
            try:
                if self.serial and self.serial.in_waiting:
                    line = self.serial.readline().decode('utf-8', errors='ignore').strip()
                    
                    if line:
                        # 只解析运动能量数据
                        mo_match = self.mo_pattern.search(line)
                        if mo_match:
                            try:
                                # 去除mo3和mo6，只保留需要的数据
                                energy_data = {
                                    'timestamp': time.time(),
                                    'mo1': float(mo_match.group(1)),
                                    'mo2': float(mo_match.group(2)),
                                    'mo4': float(mo_match.group(4)),
                                    'mo5': float(mo_match.group(5)),
                                    'label': self.current_label
                                }
                                
                                self.data_queue.put(energy_data)
                                
                                if self.recording:
                                    self.current_motion_data.append(energy_data)
                                
                                # 更新实时显示
                                self.update_realtime_display(energy_data)
                                
                            except ValueError:
                                pass  # 忽略解析错误
                                
            except Exception as e:
                print(f"Read error: {e}")
    
    def update_realtime_display(self, data):
        """更新实时数据显示"""
        self.root.after(0, self._update_display, data)
    
    def _update_display(self, data):
        """实际更新显示（主线程）"""
        # 更新数据文本
        text = f"MO1: {data['mo1']:6.0f}  MO2: {data['mo2']:6.0f}  MO4: {data['mo4']:6.0f}\n"
        text += f"MO5: {data['mo5']:6.0f}\n"
        text += f"Label: {data['label']}"
        
        self.data_text.delete(1.0, tk.END)
        self.data_text.insert(1.0, text)
        
        # 添加到绘图缓冲
        self.energy_buffer.append([data['mo1'], data['mo2'], data['mo4']])
        self.noise_buffer.append([data['mo5']])
        
        # 保持缓冲区大小
        if len(self.energy_buffer) > 100:
            self.energy_buffer.pop(0)
        if len(self.noise_buffer) > 100:
            self.noise_buffer.pop(0)
    
    def toggle_recording(self):
        """切换录制状态"""
        if not self.recording:
            self.recording = True
            self.current_label = self.motion_var.get()
            self.current_motion_data = []
            self.record_btn.config(text="Stop Recording")
            self.update_status(f"Recording {self.current_label}...")
        else:
            self.recording = False
            self.record_btn.config(text="Start Recording")
            self.update_status(f"Stopped. Collected {len(self.current_motion_data)} samples")
    
    def save_current_data(self):
        """保存当前录制的数据到统一文件"""
        if not self.current_motion_data:
            messagebox.showwarning("No Data", "No data to save")
            return
        
        # 转换为DataFrame
        df_new = pd.DataFrame(self.current_motion_data)
        
        # 追加到现有文件或创建新文件
        if os.path.exists(self.data_file):
            df_existing = pd.read_csv(self.data_file)
            df_combined = pd.concat([df_existing, df_new], ignore_index=True)
        else:
            df_combined = df_new
        
        # 保存
        df_combined.to_csv(self.data_file, index=False)
        
        # 显示统计信息
        label_counts = df_combined['label'].value_counts()
        
        info_msg = f"Saved {len(self.current_motion_data)} samples of '{self.current_label}'\n\n"
        info_msg += "Total samples per label:\n"
        for label, count in label_counts.items():
            info_msg += f"{label}: {count}\n"
        
        messagebox.showinfo("Success", info_msg)
        self.update_status(f"Data saved to {self.data_file}")
        
        # 清空当前数据
        self.current_motion_data = []
    
    def update_status(self, message):
        """更新状态显示"""
        timestamp = datetime.now().strftime("%H:%M:%S")
        self.status_text.insert(tk.END, f"[{timestamp}] {message}\n")
        self.status_text.see(tk.END)
    
    def update_plots(self, frame):
        """更新图表"""
        if not self.energy_buffer:
            return
        
        # 能量图
        energy_array = np.array(self.energy_buffer)
        x = range(len(energy_array))
        
        self.ax1.clear()
        self.ax1.plot(x, energy_array[:, 0], 'r-', label='MO1', linewidth=2)
        self.ax1.plot(x, energy_array[:, 1], 'g-', label='MO2', linewidth=2)
        self.ax1.plot(x, energy_array[:, 2], 'b-', label='MO4', linewidth=2)
        self.ax1.set_ylabel('Energy Level')
        self.ax1.set_title(f'Motion Energy - {self.current_label}')
        self.ax1.legend()
        self.ax1.set_ylim(-100, 100)
        self.ax1.grid(True, alpha=0.3)
        
        # 噪声图
        if self.noise_buffer:
            noise_array = np.array(self.noise_buffer)
            self.ax2.clear()
            self.ax2.plot(x, noise_array[:, 0], 'c-', label='MO5', linewidth=2)
            self.ax2.set_ylabel('Noise Level')
            self.ax2.set_title('Noise Analysis')
            self.ax2.legend()
            self.ax2.grid(True, alpha=0.3)
        
        self.canvas.draw()
    
    def run(self):
        """运行主程序"""
        self.root.mainloop()


if __name__ == "__main__":
    app = WS63DataCollectionSystem()
    app.run()