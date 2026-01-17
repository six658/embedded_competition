import os
import json
import numpy as np
import tensorflow as tf
from model_service.tfserving_model_service import TfServingBaseService

class MLPService(TfServingBaseService):

    def __init__(self, model_name, model_path):
        super().__init__(model_name, model_path)
        self.model_path = model_path
        print(f"[INIT] 加载模型: {model_path}")
        
        # 加载模型
        self.model = tf.saved_model.load(self.model_path, tags=["serve"])
        self.predict_fn = self.model.signatures["serving_default"]
        
        # 打印模型输入输出信息（调试用）
        print("[DEBUG] 模型输入签名:")
        for input_tensor in self.predict_fn.inputs:
            print(f" - {input_tensor.name} (形状: {input_tensor.shape}, 类型: {input_tensor.dtype})")
            
        print("[DEBUG] 模型输出签名:")
        for output_tensor in self.predict_fn.outputs:
            print(f" - {output_tensor.name} (形状: {output_tensor.shape}, 类型: {output_tensor.dtype})")
        
        # 加载预处理资源
        self.data_min = np.load(os.path.join(self.model_path, "minmax_min.npy"))
        self.data_max = np.load(os.path.join(self.model_path, "minmax_max.npy"))
        print(f"[INIT] 加载归一化参数: min={self.data_min}, max={self.data_max}")
        
        # 加载标签映射
        with open(os.path.join(self.model_path, "label.json")) as f:
            labels = json.load(f)
            self.labels = {int(k): v for k, v in labels.items()}
        print(f"[INIT] 加载{len(self.labels)}个标签: {self.labels}")

    def _preprocess(self, data):
        # 提取输入数据
        req_data = data["data"]["req_data"]
        print(f"[DEBUG] 收到请求数据: {len(req_data)}个样本")
        
        # 处理每个样本
        features = []
        for item in req_data:
            # 获取特征值
            row = [
                item.get('receiver-1', 0.0),
                item.get('receiver-2', 0.0),
                item.get('receiver-3', 0.0),
                item.get('receiver-4', 0.0)
            ]
            features.append(row)
        
        # 转换为数组并归一化
        raw_features = np.array(features, dtype=np.float32)
        print(f"[DEBUG] 原始特征值: {raw_features}")
        
        # 归一化
        norm_features = (raw_features - self.data_min) / (self.data_max - self.data_min + 1e-6)
        print(f"[DEBUG] 归一化后特征值: {norm_features}")
        
        return norm_features

    def _inference(self, data):
        # 转换数据为TensorFlow张量
        input_tensor = tf.constant(data, dtype=tf.float32)
        print(f"[DEBUG] 推理输入张量: {input_tensor}, 形状: {input_tensor.shape}")
        
        try:
            # 尝试使用可能的输入名称
            input_names = ['dense_input', 'inputs', 'x', 'input']
            
            for name in input_names:
                try:
                    result = self.predict_fn(**{name: input_tensor})
                    print(f"[DEBUG] 成功使用输入名称: {name}")
                    return result
                except KeyError:
                    continue
            
            # 如果所有尝试都失败，使用第一个输入签名
            if self.predict_fn.inputs:
                name = self.predict_fn.inputs[0].name.split(':')[0]
                result = self.predict_fn(**{name: input_tensor})
                print(f"[DEBUG] 使用输入签名: {name}")
                return result
            else:
                # 最后尝试直接传递
                print("[DEBUG] 尝试直接调用推理函数")
                return self.predict_fn(input_tensor)
        
        except Exception as e:
            print(f"[ERROR] 推理失败: {str(e)}")
            raise

    def _postprocess(self, data):
        print("[DEBUG] 开始后处理")
        print(f"[DEBUG] 推理结果数据字典的键: {list(data.keys())}")
        
        # 尝试可能的输出名称
        output_names = ['Identity', 'outputs', 'predictions', 'softmax']
        
        predictions = None
        for name in output_names:
            if name in data:
                predictions = data[name]
                print(f"[DEBUG] 找到输出: {name}")
                break
        
        # 如果未找到，尝试使用输出签名的基本名称（不带:0后缀）
        if predictions is None and self.predict_fn.outputs:
            base_name = self.predict_fn.outputs[0].name.split(':')[0]
            if base_name in data:
                predictions = data[base_name]
                print(f"[DEBUG] 使用输出签名基本名称: {base_name}")
            else:
                print(f"[DEBUG] 未找到基本名称输出: {base_name}")
        
        # 如果仍然未找到，尝试部分匹配
        if predictions is None:
            for key in data.keys():
                if "Identity" in key:
                    predictions = data[key]
                    print(f"[DEBUG] 找到部分匹配输出: {key}")
                    break
                elif "output" in key.lower():
                    predictions = data[key]
                    print(f"[DEBUG] 找到包含'output'的输出: {key}")
                    break
        
        # 保底方案：使用字典的第一个值
        if predictions is None and data:
            predictions = next(iter(data.values()))
            key = next(iter(data.keys()))
            print(f"[DEBUG] 使用第一个输出值: {key}")
        
        # 如果所有尝试都失败，抛出明确错误
        if predictions is None:
            raise ValueError("未能在推理结果中找到有效的输出数据")
        
        # 转换为numpy数组
        if hasattr(predictions, 'numpy'):
            predictions = predictions.numpy()
        elif isinstance(predictions, tf.Tensor):
            predictions = predictions.numpy()
        else:
            predictions = np.array(predictions)
        
        print(f"[DEBUG] 模型输出: {predictions}")
        
        # 处理单样本情况
        if len(predictions.shape) == 1:
            predictions = np.expand_dims(predictions, 0)
        
        # 获取预测类别
        pred_indices = np.argmax(predictions, axis=1)
        print(f"[DEBUG] 预测索引: {pred_indices}")
        
        # 解码预测结果
        results = []
        for idx in pred_indices:
            # 确保索引是整数
            idx = int(idx)
            label = self.labels.get(idx, f"unknown_{idx}")
            results.append(label)
        
        print(f"[DEBUG] 预测结果: {results}")
        
        # 返回格式处理
        if len(results) == 1:
            return {"predict_result": results[0]}
        else:
            return {"predict_result": results}