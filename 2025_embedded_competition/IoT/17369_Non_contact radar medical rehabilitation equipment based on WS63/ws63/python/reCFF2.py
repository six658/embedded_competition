import torch
import torch.nn as nn
import torch.optim as optim
from torch.utils.data import Dataset, DataLoader
import numpy as np
import pandas as pd
from sklearn.preprocessing import StandardScaler, LabelEncoder
from sklearn.model_selection import train_test_split
import matplotlib.pyplot as plt
import seaborn as sns
from scipy import signal
import os
import json
import joblib
from datetime import datetime
import threading
import queue
import time

class RadarMotionDataset(Dataset):
    """雷达运动数据集"""
    
    def __init__(self, sequences, labels):
        self.sequences = torch.FloatTensor(sequences)
        self.labels = torch.LongTensor(labels)
    
    def __len__(self):
        return len(self.sequences)
    
    def __getitem__(self, idx):
        return self.sequences[idx], self.labels[idx]


class MotionClassifierLSTM(nn.Module):
    """LSTM运动分类器"""
    
    def __init__(self, input_size=4, hidden_size=128, num_layers=3, num_classes=6, dropout=0.3):
        super(MotionClassifierLSTM, self).__init__()
        
        # 特征提取层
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
        
        # 特征提取
        x_reshaped = x.reshape(-1, x.size(-1))
        features = self.feature_extractor(x_reshaped)
        features = features.reshape(batch_size, seq_len, -1)
        
        # LSTM
        lstm_out, _ = self.lstm(features)
        
        # 注意力机制
        attention_weights = self.attention(lstm_out)
        attended = torch.sum(lstm_out * attention_weights, dim=1)
        
        # 分类
        output = self.classifier(attended)
        return output, attention_weights


class MotionTrainingSystem:
    """运动训练系统"""
    
    def __init__(self, data_file='unified_motion_data.csv', labels_file='motion_labels.json'):
        self.data_file = data_file
        self.labels_file = labels_file
        self.model = None
        self.scaler = StandardScaler()
        self.label_encoder = LabelEncoder()
        self.sequence_length = 32  # 序列长度
        self.device = torch.device('cuda' if torch.cuda.is_available() else 'cpu')
        
        # 训练参数
        self.batch_size = 32
        self.learning_rate = 0.001
        self.epochs = 200
        
        # 实时预测
        self.prediction_queue = queue.Queue()
        self.is_predicting = False
        
    def load_and_preprocess_data(self):
        """加载和预处理数据"""
        print("Loading data...")
        df = pd.read_csv(self.data_file)
        
        # 提取特征和标签 - 只使用mo1, mo2, mo4, mo5
        feature_columns = ['mo1', 'mo2', 'mo4', 'mo5']
        X = df[feature_columns].values
        y = df['label'].values
        
        # 数据增强
        X_augmented, y_augmented = self.augment_data(X, y)
        
        # 标准化
        X_scaled = self.scaler.fit_transform(X_augmented)
        
        # 编码标签
        y_encoded = self.label_encoder.fit_transform(y_augmented)
        
        # 创建序列
        sequences, labels = self.create_sequences(X_scaled, y_encoded)
        
        # 特征工程 - 添加导数和统计特征
        sequences = self.extract_advanced_features(sequences)
        
        return sequences, labels
    
    def augment_data(self, X, y):
        """数据增强"""
        augmented_X = [X]
        augmented_y = [y]
        
        # 添加噪声
        noise_level = 0.05
        noisy_X = X + np.random.normal(0, noise_level * np.std(X), X.shape)
        augmented_X.append(noisy_X)
        augmented_y.append(y)
        
        # 时间拉伸
        stretch_factors = [0.9, 1.1]
        for factor in stretch_factors:
            stretched_X = []
            for i in range(0, len(X), 100):  # 每100个样本处理一次
                segment = X[i:i+100]
                if len(segment) > 10:
                    indices = np.linspace(0, len(segment)-1, int(len(segment)*factor))
                    stretched = np.array([segment[int(idx)] for idx in indices])
                    stretched_X.extend(stretched)
            
            if len(stretched_X) > 0:
                stretched_X = np.array(stretched_X[:len(X)])  # 确保长度一致
                augmented_X.append(stretched_X)
                augmented_y.append(y[:len(stretched_X)])
        
        return np.vstack(augmented_X), np.hstack(augmented_y)
    
    def create_sequences(self, X, y):
        """创建序列数据"""
        sequences = []
        labels = []
        
        # 按标签分组
        unique_labels = np.unique(y)
        
        for label in unique_labels:
            label_indices = np.where(y == label)[0]
            
            # 使用滑动窗口创建序列
            for i in range(len(label_indices) - self.sequence_length):
                if i + self.sequence_length < len(label_indices):
                    seq_indices = label_indices[i:i + self.sequence_length]
                    # 确保序列连续
                    if seq_indices[-1] - seq_indices[0] == self.sequence_length - 1:
                        sequences.append(X[seq_indices])
                        labels.append(label)
        
        return np.array(sequences), np.array(labels)
    
    def extract_advanced_features(self, sequences):
        """提取高级特征"""
        n_samples, seq_len, n_features = sequences.shape
        advanced_features = []
        
        for seq in sequences:
            # 原始特征
            features = [seq]
            
            # 一阶导数（速度）
            velocity = np.gradient(seq, axis=0)
            features.append(velocity)
            
            # 二阶导数（加速度）
            acceleration = np.gradient(velocity, axis=0)
            features.append(acceleration)
            
            # 频域特征（每个特征的FFT）
            fft_features = []
            for i in range(n_features):
                fft_vals = np.abs(np.fft.fft(seq[:, i]))[:seq_len//2]
                fft_features.append(fft_vals[:seq_len//4])  # 取前25%的频率分量
            fft_features = np.array(fft_features).T
            
            # 统计特征
            stats = []
            for i in range(seq_len):
                window = seq[max(0, i-5):min(seq_len, i+5)]  # 局部窗口
                local_stats = []
                for j in range(n_features):
                    local_stats.extend([
                        np.mean(window[:, j]),
                        np.std(window[:, j]),
                        np.max(window[:, j]) - np.min(window[:, j])
                    ])
                stats.append(local_stats)
            stats = np.array(stats)
            
            # 合并所有特征
            combined = np.concatenate([
                features[0],  # 原始
                velocity,     # 速度
                acceleration, # 加速度
                # 注意：确保所有特征维度匹配
            ], axis=1)
            
            advanced_features.append(combined)
        
        return np.array(advanced_features)
    
    def train_model(self):
        """训练模型"""
        # 加载数据
        sequences, labels = self.load_and_preprocess_data()
        
        # 划分数据集
        X_train, X_val, y_train, y_val = train_test_split(
            sequences, labels, test_size=0.2, random_state=42, stratify=labels
        )
        
        # 创建数据加载器
        train_dataset = RadarMotionDataset(X_train, y_train)
        val_dataset = RadarMotionDataset(X_val, y_val)
        
        train_loader = DataLoader(train_dataset, batch_size=self.batch_size, shuffle=True)
        val_loader = DataLoader(val_dataset, batch_size=self.batch_size, shuffle=False)
        
        # 初始化模型
        input_size = X_train.shape[2]
        num_classes = len(np.unique(labels))
        self.model = MotionClassifierLSTM(
            input_size=input_size,
            num_classes=num_classes
        ).to(self.device)
        
        # 损失函数和优化器
        criterion = nn.CrossEntropyLoss()
        optimizer = optim.AdamW(self.model.parameters(), lr=self.learning_rate, weight_decay=0.01)
        scheduler = optim.lr_scheduler.ReduceLROnPlateau(optimizer, 'min', patience=10)
        
        # 训练记录
        train_losses = []
        val_losses = []
        train_accs = []
        val_accs = []
        
        print(f"Training on {self.device}")
        print(f"Train samples: {len(X_train)}, Val samples: {len(X_val)}")
        
        best_val_acc = 0
        
        for epoch in range(self.epochs):
            # 训练阶段
            self.model.train()
            train_loss = 0
            train_correct = 0
            train_total = 0
            
            for sequences, labels in train_loader:
                sequences, labels = sequences.to(self.device), labels.to(self.device)
                
                optimizer.zero_grad()
                outputs, _ = self.model(sequences)
                loss = criterion(outputs, labels)
                loss.backward()
                optimizer.step()
                
                train_loss += loss.item()
                _, predicted = outputs.max(1)
                train_total += labels.size(0)
                train_correct += predicted.eq(labels).sum().item()
            
            train_loss /= len(train_loader)
            train_acc = train_correct / train_total
            
            # 验证阶段
            self.model.eval()
            val_loss = 0
            val_correct = 0
            val_total = 0
            
            with torch.no_grad():
                for sequences, labels in val_loader:
                    sequences, labels = sequences.to(self.device), labels.to(self.device)
                    outputs, _ = self.model(sequences)
                    loss = criterion(outputs, labels)
                    
                    val_loss += loss.item()
                    _, predicted = outputs.max(1)
                    val_total += labels.size(0)
                    val_correct += predicted.eq(labels).sum().item()
            
            val_loss /= len(val_loader)
            val_acc = val_correct / val_total
            
            # 记录
            train_losses.append(train_loss)
            val_losses.append(val_loss)
            train_accs.append(train_acc)
            val_accs.append(val_acc)
            
            # 学习率调整
            scheduler.step(val_loss)
            
            # 保存最佳模型
            if val_acc > best_val_acc:
                best_val_acc = val_acc
                self.save_model()
            
            if epoch % 10 == 0:
                print(f"Epoch {epoch}/{self.epochs} - "
                      f"Train Loss: {train_loss:.4f}, Train Acc: {train_acc:.4f} - "
                      f"Val Loss: {val_loss:.4f}, Val Acc: {val_acc:.4f}")
        
        print(f"Best validation accuracy: {best_val_acc:.4f}")
        
        # 绘制训练曲线
        self.plot_training_history(train_losses, val_losses, train_accs, val_accs)
        
        return best_val_acc
    
    def plot_training_history(self, train_losses, val_losses, train_accs, val_accs):
        """绘制训练历史"""
        fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10, 8))
        
        # 损失曲线
        ax1.plot(train_losses, label='Train Loss')
        ax1.plot(val_losses, label='Val Loss')
        ax1.set_title('Training and Validation Loss')
        ax1.set_xlabel('Epoch')
        ax1.set_ylabel('Loss')
        ax1.legend()
        ax1.grid(True)
        
        # 准确率曲线
        ax2.plot(train_accs, label='Train Accuracy')
        ax2.plot(val_accs, label='Val Accuracy')
        ax2.set_title('Training and Validation Accuracy')
        ax2.set_xlabel('Epoch')
        ax2.set_ylabel('Accuracy')
        ax2.legend()
        ax2.grid(True)
        
        plt.tight_layout()
        plt.savefig('training_history.png')
        plt.show()
    
    def save_model(self):
        """保存模型"""
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        model_path = f'motion_model_{timestamp}.pth'
        
        # 保存模型状态
        torch.save({
            'model_state_dict': self.model.state_dict(),
            'scaler': self.scaler,
            'label_encoder': self.label_encoder,
            'sequence_length': self.sequence_length,
            'input_size': self.model.feature_extractor[0].in_features,
            'num_classes': self.model.classifier[-1].out_features
        }, model_path)
        
        # 保存最新模型路径
        with open('latest_model.txt', 'w') as f:
            f.write(model_path)
        
        print(f"Model saved to {model_path}")
    
    def load_model(self, model_path=None):
        """加载模型"""
        if model_path is None:
            with open('latest_model.txt', 'r') as f:
                model_path = f.read().strip()
        
        checkpoint = torch.load(model_path, map_location=self.device)
        
        self.scaler = checkpoint['scaler']
        self.label_encoder = checkpoint['label_encoder']
        self.sequence_length = checkpoint['sequence_length']
        
        self.model = MotionClassifierLSTM(
            input_size=checkpoint['input_size'],
            num_classes=checkpoint['num_classes']
        ).to(self.device)
        
        self.model.load_state_dict(checkpoint['model_state_dict'])
        self.model.eval()
        
        print(f"Model loaded from {model_path}")
    
    def predict_motion(self, energy_data):
        """预测单个运动"""
        if self.model is None:
            raise ValueError("Model not loaded")
        
        # 确保数据是正确的形状
        if len(energy_data) < self.sequence_length:
            return None
        
        # 取最后的序列
        sequence = energy_data[-self.sequence_length:]
        sequence = self.scaler.transform(sequence)
        
        # 转换为张量
        sequence_tensor = torch.FloatTensor(sequence).unsqueeze(0).to(self.device)
        
        # 预测
        with torch.no_grad():
            output, attention = self.model(sequence_tensor)
            probabilities = torch.softmax(output, dim=1)
            predicted_idx = torch.argmax(output, dim=1).item()
            confidence = probabilities[0, predicted_idx].item()
        
        # 解码标签
        predicted_label = self.label_encoder.inverse_transform([predicted_idx])[0]
        
        return {
            'label': predicted_label,
            'confidence': confidence,
            'probabilities': probabilities.cpu().numpy()[0],
            'attention': attention.cpu().numpy()[0]
        }
    
    def start_realtime_prediction(self):
        """启动实时预测线程"""
        self.is_predicting = True
        self.prediction_thread = threading.Thread(target=self._prediction_worker)
        self.prediction_thread.start()
    
    def stop_realtime_prediction(self):
        """停止实时预测"""
        self.is_predicting = False
        if hasattr(self, 'prediction_thread'):
            self.prediction_thread.join()
    
    def _prediction_worker(self):
        """预测工作线程"""
        buffer = []
        
        while self.is_predicting:
            if not self.prediction_queue.empty():
                # 获取新数据
                energy_data = self.prediction_queue.get()
                buffer.append(energy_data)
                
                # 保持缓冲区大小
                if len(buffer) > self.sequence_length * 2:
                    buffer.pop(0)
                
                # 如果有足够的数据，进行预测
                if len(buffer) >= self.sequence_length:
                    # 提取特征 - 只使用mo1, mo2, mo4, mo5
                    features = [[d['mo1'], d['mo2'], d['mo4'], d['mo5']] for d in buffer]
                    
                    # 预测
                    result = self.predict_motion(features)
                    
                    if result and result['confidence'] > 0.6:  # 置信度阈值
                        print(f"Detected: {result['label']} "
                              f"(confidence: {result['confidence']:.2f})")
                
            time.sleep(0.1)  # 100ms预测间隔


class MotionCountingSystem:
    """运动计数系统"""
    
    def __init__(self, model_system):
        self.model_system = model_system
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
            elif dominant_motion == 'idle' and self.last_motion != 'idle':
                # 动作结束，计数
                if self.motion_started:
                    self.motion_counts[self.last_motion] = \
                        self.motion_counts.get(self.last_motion, 0) + 1
                    print(f"Completed: {self.last_motion} "
                          f"(Total: {self.motion_counts[self.last_motion]})")
                    self.motion_started = False
                self.last_motion = 'idle'
            elif dominant_motion != self.last_motion and dominant_motion != 'idle':
                # 动作类型改变
                if self.motion_started:
                    self.motion_counts[self.last_motion] = \
                        self.motion_counts.get(self.last_motion, 0) + 1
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


# 主训练函数
def train_motion_model():
    """训练运动分类模型"""
    print("="*50)
    print("Motion Classification Model Training")
    print("="*50)
    
    # 检查数据文件
    if not os.path.exists('unified_motion_data.csv'):
        print("Error: Data file not found. Please collect data first.")
        return
    
    # 创建训练系统
    trainer = MotionTrainingSystem()
    
    # 训练模型
    accuracy = trainer.train_model()
    
    print(f"\nTraining completed! Best accuracy: {accuracy:.2%}")
    print("Model saved successfully.")
    
    return trainer


if __name__ == "__main__":
    # 训练模型
    trainer = train_motion_model()