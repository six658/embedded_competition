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
import torch
import torch.nn as nn
import os
from datetime import datetime
import json

class MotionClassifierLSTM(nn.Module):
    """LSTM运动分类器"""
    
    def __init__(self, input_size=4, hidden_size=128, num_layers=3, num_classes=6, dropout=0.3):
        super(MotionClassifierLSTM, self).__init__()
        
        # Print the input size for debugging
        print(f"Model initialized with input_size={input_size}")
        
        # Feature extraction layer - modified to handle dynamic input size
        self.feature_extractor = nn.Sequential(
            nn.Linear(input_size, 64),
            nn.ReLU(),
            nn.BatchNorm1d(64),
            nn.Dropout(0.2)
        )
        
        # LSTM层
        self.lstm = nn.LSTM(
            input_size=64,
            hidden_size=hidden_size,
            num_layers=num_layers,
            batch_first=True,
            dropout=dropout,
            bidirectional=True
        )
        
        # 注意力机制
        self.attention = nn.Sequential(
            nn.Linear(hidden_size * 2, hidden_size),
            nn.Tanh(),
            nn.Linear(hidden_size, 1),
            nn.Softmax(dim=1)
        )
        
        # 分类层
        self.classifier = nn.Sequential(
            nn.Linear(hidden_size * 2, 256),
            nn.ReLU(),
            nn.BatchNorm1d(256),
            nn.Dropout(0.3),
            nn.Linear(256, 128),
            nn.ReLU(),
            nn.BatchNorm1d(128),
            nn.Dropout(0.3),
            nn.Linear(128, num_classes)
        )
    
    def forward(self, x):
        # x shape: (batch, sequence, features)
        batch_size, seq_len, _ = x.size()
        
        try:
            # Feature extraction
            x_reshaped = x.reshape(-1, x.size(-1))
            features = self.feature_extractor(x_reshaped)
            features = features.reshape(batch_size, seq_len, -1)
            
            # LSTM
            lstm_out, _ = self.lstm(features)
            
            # Attention mechanism
            attention_weights = self.attention(lstm_out)
            attended = torch.sum(lstm_out * attention_weights, dim=1)
            
            # Classification
            output = self.classifier(attended)
            return output, attention_weights
            
        except Exception as e:
            print(f"Forward pass error: {e}")
            print(f"Input tensor shape: {x.size()}")
            print(f"Reshaped tensor shape: {x_reshaped.size() if 'x_reshaped' in locals() else 'Not created'}")
            if 'features' in locals():
                print(f"Features shape: {features.size()}")
            if 'lstm_out' in locals():
                print(f"LSTM output shape: {lstm_out.size()}")
            raise


class WS63RealTimeMotionRecognizer:
    """WS63运动实时识别系统"""
    
    def __init__(self):
        self.root = tk.Tk()
        self.root.title("WS63 Motion Recognition & Counting System")
        self.root.geometry("1400x900")
        
        # 串口设置
        self.port = 'com6'
        self.baudrate = 115200
        self.serial = None
        self.running = False
        
        # 数据存储
        self.data_queue = queue.Queue()
        self.motion_buffer = []
        self.sequence_length = 32  # 匹配模型的序列长度
        
        # 解析模式
        self.mo_pattern = re.compile(r'mo:([^,\s]+),([^,\s]+),([^,\s]+),([^,\s]+),([^,\s]+),([^,\s]+)')
        
        # 模型和计数系统
        self.device = torch.device('cuda' if torch.cuda.is_available() else 'cpu')
        self.model = None
        self.model_loaded = False
        self.counter = None
        
        # 预测结果和置信度阈值
        self.confidence_threshold = 0.6  # 置信度阈值
        self.current_prediction = None
        self.prediction_history = []
        
        # 计数统计
        self.motion_counts = {}
        
        # 创建界面
        self.create_widgets()
        self.init_plots()
        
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
        conn_frame = ttk.LabelFrame(control_panel, text="Connection Settings")
        conn_frame.pack(fill=tk.X, pady=(0, 10))
        
        ttk.Label(conn_frame, text="Port:").grid(row=0, column=0, padx=5, pady=5)
        self.port_var = tk.StringVar(value=self.port)
        port_entry = ttk.Entry(conn_frame, textvariable=self.port_var, width=10)
        port_entry.grid(row=0, column=1, padx=5, pady=5)
        
        self.connect_btn = ttk.Button(conn_frame, text="Connect", 
                                     command=self.toggle_connection, width=15)
        self.connect_btn.grid(row=0, column=2, padx=5, pady=5)
        
        # 模型控制
        model_frame = ttk.LabelFrame(control_panel, text="Model Controls")
        model_frame.pack(fill=tk.X, pady=(0, 10))
        
        self.model_path_var = tk.StringVar()
        if os.path.exists('latest_model.txt'):
            with open('latest_model.txt', 'r') as f:
                self.model_path_var.set(f.read().strip())
        
        ttk.Label(model_frame, text="Model:").grid(row=0, column=0, padx=5, pady=5, sticky='w')
        model_label = ttk.Label(model_frame, textvariable=self.model_path_var, width=30)
        model_label.grid(row=0, column=1, padx=5, pady=5)
        
        load_btn = ttk.Button(model_frame, text="Load Model", 
                             command=self.load_model, width=15)
        load_btn.grid(row=1, column=0, columnspan=2, padx=5, pady=5)
        
        # 置信度阈值调整
        threshold_frame = ttk.Frame(model_frame)
        threshold_frame.grid(row=2, column=0, columnspan=2, padx=5, pady=5)
        
        ttk.Label(threshold_frame, text="Confidence Threshold:").pack(side=tk.LEFT)
        
        self.threshold_var = tk.DoubleVar(value=self.confidence_threshold)
        threshold_scale = ttk.Scale(threshold_frame, from_=0.0, to=1.0, 
                                  variable=self.threshold_var, 
                                  command=self.update_threshold)
        threshold_scale.pack(side=tk.LEFT, padx=5)
        
        threshold_label = ttk.Label(threshold_frame, textvariable=self.threshold_var)
        threshold_label.pack(side=tk.LEFT)
        
        # 计数统计
        count_frame = ttk.LabelFrame(control_panel, text="Motion Counts")
        count_frame.pack(fill=tk.BOTH, expand=True, pady=(0, 10))
        
        self.count_text = tk.Text(count_frame, height=10, width=35)
        self.count_text.pack(padx=5, pady=5, fill=tk.BOTH, expand=True)
        
        # 重置计数按钮
        reset_btn = ttk.Button(count_frame, text="Reset Counts", 
                              command=self.reset_counts, width=15)
        reset_btn.pack(padx=5, pady=5)
        
        # 状态显示
        status_frame = ttk.LabelFrame(control_panel, text="Status")
        status_frame.pack(fill=tk.X, pady=(0, 10))
        
        self.status_text = tk.Text(status_frame, height=5, width=40)
        self.status_text.pack(padx=5, pady=5)
        
        # 右侧图表和数据区域
        right_panel = ttk.Frame(main_container)
        right_panel.pack(side=tk.RIGHT, fill=tk.BOTH, expand=True)
        
        # 实时数据显示
        data_frame = ttk.LabelFrame(right_panel, text="Real-time Data")
        data_frame.pack(fill=tk.X, pady=(0, 10))
        
        self.data_text = tk.Text(data_frame, height=4, width=80)
        self.data_text.pack(padx=5, pady=5)
        
        # 预测结果显示
        prediction_frame = ttk.LabelFrame(right_panel, text="Prediction Result")
        prediction_frame.pack(fill=tk.X, pady=(0, 10))
        
        self.prediction_label = ttk.Label(prediction_frame, text="No prediction", 
                                         font=("Arial", 24))
        self.prediction_label.pack(padx=5, pady=5)
        
        self.confidence_var = tk.StringVar(value="Confidence: N/A")
        confidence_label = ttk.Label(prediction_frame, textvariable=self.confidence_var)
        confidence_label.pack(padx=5, pady=5)
        
        # 图表区域
        self.plot_frame = ttk.Frame(right_panel)
        self.plot_frame.pack(fill=tk.BOTH, expand=True)
        
    def init_plots(self):
        """初始化图表"""
        self.fig, (self.ax1, self.ax2, self.ax3) = plt.subplots(3, 1, figsize=(10, 8))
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
        self.ax2.grid(True, alpha=0.3)
        
        # 预测置信度
        self.ax3.set_ylabel('Confidence')
        self.ax3.set_title('Prediction Confidence')
        self.ax3.set_ylim(0, 1)
        self.ax3.set_xlabel('Time (samples)')
        self.ax3.grid(True, alpha=0.3)
        
        # 嵌入到Tkinter
        self.canvas = FigureCanvasTkAgg(self.fig, master=self.plot_frame)
        self.canvas.get_tk_widget().pack(fill=tk.BOTH, expand=True)
        
        # 数据缓冲
        self.energy_buffer = []
        self.noise_buffer = []
        self.confidence_buffer = []
        
        # 启动动画
        self.ani = FuncAnimation(self.fig, self.update_plots, interval=100)
    
    def toggle_connection(self):
        """切换串口连接"""
        if self.serial is None:
            try:
                self.port = self.port_var.get()
                self.serial = serial.Serial(self.port, self.baudrate, timeout=0.1)
                self.connect_btn.config(text="Disconnect")
                
                # 启动读取线程
                self.running = True
                self.read_thread = threading.Thread(target=self.read_serial_data)
                self.read_thread.start()
                
                # 启动预测线程
                if self.model_loaded:
                    self.prediction_thread = threading.Thread(target=self.prediction_worker)
                    self.prediction_thread.start()
                
                self.update_status("Connected to " + self.port)
                
            except Exception as e:
                messagebox.showerror("连接错误", str(e))
        else:
            self.running = False
            if hasattr(self, 'read_thread'):
                self.read_thread.join()
            
            if hasattr(self, 'prediction_thread'):
                self.prediction_thread.join()
            
            self.serial.close()
            self.serial = None
            self.connect_btn.config(text="Connect")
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
                                    'mo5': float(mo_match.group(5))
                                }
                                
                                self.data_queue.put(energy_data)
                                
                                # 添加到缓冲区
                                self.motion_buffer.append(energy_data)
                                if len(self.motion_buffer) > self.sequence_length * 2:
                                    self.motion_buffer.pop(0)
                                
                                # 更新实时显示
                                self.update_realtime_display(energy_data)
                                
                            except ValueError:
                                pass  # 忽略解析错误
                                
            except Exception as e:
                print(f"Read error: {e}")
                self.update_status(f"Read error: {e}")
    
    def update_realtime_display(self, data):
        """更新实时数据显示"""
        self.root.after(0, self._update_display, data)
    
    def _update_display(self, data):
        """实际更新显示（主线程）"""
        # 更新数据文本
        text = f"MO1: {data['mo1']:6.0f}  MO2: {data['mo2']:6.0f}  MO4: {data['mo4']:6.0f}\n"
        text += f"MO5: {data['mo5']:6.0f}"
        
        self.data_text.delete(1.0, tk.END)
        self.data_text.insert(1.0, text)
        
        # 添加到绘图缓冲
        self.energy_buffer.append([data['mo1'], data['mo2'], data['mo4']])
        self.noise_buffer.append([data['mo5']])
        
        # 保持缓冲区大小
        max_buffer = 100
        if len(self.energy_buffer) > max_buffer:
            self.energy_buffer.pop(0)
        if len(self.noise_buffer) > max_buffer:
            self.noise_buffer.pop(0)
    
    def load_model(self):
        """Load model"""
        if not os.path.exists('latest_model.txt'):
            messagebox.showerror("Error", "Model not found. Please train a model first.")
            return
        
        try:
            with open('latest_model.txt', 'r') as f:
                model_path = f.read().strip()
            
            # Load checkpoint
            checkpoint = torch.load(model_path, map_location=self.device)
            
            # Extract model parameters
            self.scaler = checkpoint['scaler']
            self.label_encoder = checkpoint['label_encoder']
            self.sequence_length = checkpoint['sequence_length']
            input_size = checkpoint['input_size']
            num_classes = checkpoint['num_classes']
            
            # Print checkpoint info for debugging
            print(f"Loaded model info:")
            print(f"  input_size: {input_size}")
            print(f"  num_classes: {num_classes}")
            print(f"  sequence_length: {self.sequence_length}")
            print(f"  label classes: {self.label_encoder.classes_}")
            
            # Create model with correct parameters
            self.model = MotionClassifierLSTM(
                input_size=input_size,
                num_classes=num_classes
            ).to(self.device)
            
            # Load weights
            self.model.load_state_dict(checkpoint['model_state_dict'])
            self.model.eval()
            
            self.model_loaded = True
            self.model_path_var.set(os.path.basename(model_path))
            
            # Initialize counter system
            self.counter = MotionCountingSystem(self)
            
            # Start prediction thread if connected
            if self.running and not hasattr(self, 'prediction_thread'):
                self.prediction_thread = threading.Thread(target=self.prediction_worker)
                self.prediction_thread.start()
            
            self.update_status(f"Model loaded: {model_path}")
            messagebox.showinfo("Success", f"Model loaded successfully: {os.path.basename(model_path)}")
            
        except Exception as e:
            messagebox.showerror("Error", f"Failed to load model: {str(e)}")
            self.update_status(f"Model loading failed: {str(e)}")
            import traceback
            traceback.print_exc()
    
    def predict_motion(self):
        """Predict current motion"""
        if not self.model_loaded or len(self.motion_buffer) < self.sequence_length:
            return None
        
        try:
            # Get the last sequence
            sequence = self.motion_buffer[-self.sequence_length:]
            features = [[d['mo1'], d['mo2'], d['mo4'], d['mo5']] for d in sequence]
            
            # Standardize
            features_scaled = self.scaler.transform(features)
            
            # Convert to tensor
            sequence_tensor = torch.FloatTensor(features_scaled).unsqueeze(0).to(self.device)
            
            # Check the shape before prediction
            batch_size, seq_len, feature_dim = sequence_tensor.size()
            expected_input_size = self.model.feature_extractor[0].in_features
            
            if feature_dim != expected_input_size:
                self.update_status(f"Feature dimension mismatch: got {feature_dim}, expected {expected_input_size}")
                # Try to adapt the input shape if possible
                if feature_dim < expected_input_size:
                    # Pad with zeros
                    padding = torch.zeros(batch_size, seq_len, expected_input_size - feature_dim).to(self.device)
                    sequence_tensor = torch.cat([sequence_tensor, padding], dim=2)
                elif feature_dim > expected_input_size:
                    # Truncate
                    sequence_tensor = sequence_tensor[:, :, :expected_input_size]
                
                self.update_status(f"Adjusted input shape to {sequence_tensor.size()}")
            
            # Prediction
            with torch.no_grad():
                output, attention = self.model(sequence_tensor)
                probabilities = torch.softmax(output, dim=1)
                predicted_idx = torch.argmax(output, dim=1).item()
                confidence = probabilities[0, predicted_idx].item()
            
            # Decode label
            predicted_label = self.label_encoder.inverse_transform([predicted_idx])[0]
            
            return {
                'label': predicted_label,
                'confidence': confidence,
                'probabilities': probabilities.cpu().detach().tolist()[0],  # 修复：使用tolist()替代numpy()
                'attention': attention.cpu().detach().tolist()[0]  # 修复：使用tolist()替代numpy()
            }
            
        except Exception as e:
            self.update_status(f"Prediction error: {e}")
            import traceback
            self.update_status(traceback.format_exc())
            return None
    
    def prediction_worker(self):
        """预测工作线程"""
        while self.running and self.model_loaded:
            try:
                prediction = self.predict_motion()
                
                if prediction:
                    self.current_prediction = prediction
                    self.prediction_history.append(prediction)
                    if len(self.prediction_history) > 100:
                        self.prediction_history.pop(0)
                    
                    # 更新置信度缓冲
                    self.confidence_buffer.append(prediction['confidence'])
                    if len(self.confidence_buffer) > 100:
                        self.confidence_buffer.pop(0)
                    
                    # 更新UI
                    self.root.after(0, self.update_prediction_display)
                    
                    # 更新计数
                    if self.counter and prediction['confidence'] >= self.confidence_threshold:
                        self.counter.process_prediction(prediction)
                        self.root.after(0, self.update_count_display)
                
            except Exception as e:
                print(f"Prediction error: {e}")
                self.update_status(f"Prediction error: {e}")
            
            time.sleep(0.1)  # 100ms预测间隔
    
    def update_prediction_display(self):
        """更新预测结果显示"""
        if self.current_prediction:
            label = self.current_prediction['label']
            confidence = self.current_prediction['confidence']
            
            # 判断是否高于阈值
            if confidence >= self.confidence_threshold:
                self.prediction_label.config(text=label.upper(), foreground="green")
            else:
                self.prediction_label.config(text=label, foreground="gray")
            
            self.confidence_var.set(f"Confidence: {confidence:.2f}")
    
    def update_count_display(self):
        """更新计数显示"""
        if self.counter:
            counts = self.counter.get_counts()
            
            self.count_text.delete(1.0, tk.END)
            
            if counts:
                for motion, count in counts.items():
                    self.count_text.insert(tk.END, f"{motion}: {count}\n")
            else:
                self.count_text.insert(tk.END, "No counts yet")
    
    def reset_counts(self):
        """重置计数"""
        if self.counter:
            self.counter.reset_counts()
            self.update_count_display()
            self.update_status("Counts reset")
    
    def update_threshold(self, value):
        """更新置信度阈值"""
        self.confidence_threshold = self.threshold_var.get()
    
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
        self.ax1.set_title('Motion Energy')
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
            self.ax2.set_ylim(min(100000, np.min(noise_array[:, 0])*0.9), 
                             max(500000, np.max(noise_array[:, 0])*1.1))
            self.ax2.grid(True, alpha=0.3)
        
        # 置信度图
        if self.confidence_buffer:
            conf_array = np.array(self.confidence_buffer)
            x_conf = range(len(conf_array))
            
            self.ax3.clear()
            self.ax3.plot(x_conf, conf_array, 'm-', linewidth=2)
            self.ax3.axhline(y=self.confidence_threshold, color='r', linestyle='--', alpha=0.7)
            self.ax3.set_ylabel('Confidence')
            self.ax3.set_title('Prediction Confidence')
            self.ax3.set_ylim(0, 1)
            self.ax3.grid(True, alpha=0.3)
        
        self.canvas.draw()
    
    def update_status(self, message):
        """更新状态显示"""
        timestamp = datetime.now().strftime("%H:%M:%S")
        self.status_text.insert(tk.END, f"[{timestamp}] {message}\n")
        self.status_text.see(tk.END)
    
    def run(self):
        """运行主程序"""
        self.root.mainloop()


class MotionCountingSystem:
    """运动计数系统"""
    
    def __init__(self, app):
        self.app = app
        self.motion_counts = {}
        self.last_motion = 'idle'
        self.motion_started = False
        self.motion_buffer = []
        self.min_motion_duration = 10  # 最小动作持续帧数
        
    def process_prediction(self, prediction):
        """处理预测结果进行计数"""
        if prediction is None:
            return
        
        current_motion = prediction['label']
        confidence = prediction['confidence']
        
        # 更新缓冲区
        self.motion_buffer.append(current_motion)
        if len(self.motion_buffer) > self.min_motion_duration:
            self.motion_buffer.pop(0)
        
        # 检测动作模式
        if len(self.motion_buffer) == self.min_motion_duration:
            # 计算最常见的动作
            motion_counts = {}
            for motion in self.motion_buffer:
                motion_counts[motion] = motion_counts.get(motion, 0) + 1
            
            dominant_motion = max(motion_counts, key=motion_counts.get)
            
            # 检测动作变化
            if dominant_motion != 'idle' and self.last_motion == 'idle':
                # 新动作开始
                self.motion_started = True
                self.last_motion = dominant_motion
                self.app.update_status(f"Motion started: {dominant_motion}")
            elif dominant_motion == 'idle' and self.last_motion != 'idle':
                # 动作结束，计数
                if self.motion_started:
                    self.motion_counts[self.last_motion] = \
                        self.motion_counts.get(self.last_motion, 0) + 1
                    self.app.update_status(f"Motion completed: {self.last_motion} "
                          f"(Total: {self.motion_counts[self.last_motion]})")
                    self.motion_started = False
                self.last_motion = 'idle'
            elif dominant_motion != self.last_motion and dominant_motion != 'idle':
                # 动作类型改变
                if self.motion_started:
                    self.motion_counts[self.last_motion] = \
                        self.motion_counts.get(self.last_motion, 0) + 1
                    self.app.update_status(f"Motion changed: {self.last_motion} -> {dominant_motion}")
                self.last_motion = dominant_motion
                self.motion_started = True
    
    def get_counts(self):
        """获取计数结果"""
        return self.motion_counts
    
    def reset_counts(self):
        """重置计数"""
        self.motion_counts = {}
        self.last_motion = 'idle'
        self.motion_started = False
        self.motion_buffer = []


if __name__ == "__main__":
    app = WS63RealTimeMotionRecognizer()
    app.run()