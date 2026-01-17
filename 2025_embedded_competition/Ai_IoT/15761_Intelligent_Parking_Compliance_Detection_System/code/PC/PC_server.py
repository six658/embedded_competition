'''
主函数
本代码实现摄像头RTSP串流到VLC，接收小程序指令截图并保存到本地和上传到小程序与服务器
同时通过串口接收HI3516开发板的检测结果，更新小程序状态栏。
'''
import cv2
import threading
import time
import base64
import os
from flask import Flask, jsonify, request
from flask_cors import CORS
import socket
from datetime import datetime
import requests
import queue
import serial
import re
import numpy as np
import mss  # 屏幕截图库

# ================== 配置参数 ===================================
# 视频流和服务器配置
RTSP_URL = os.getenv("RTSP_URL")
SERVER_PORT = 5000  # 服务器端口
SAVE_FOLDER = os.getenv("SAVE_FOLDER")  # 图片保存目录
SAVE_TO_DISK = True  # 是否保存截图到本地磁盘
UPLOAD_URL =os.getenv("UPLOAD_URL")  # 图片上传地址
STATUS_URL_TEMPLATE = os.getenv("STATUS_URL_TEMPLATE")  # 状态查询URL模板
MAX_POLL_ATTEMPTS = 60   # 最大轮询次数
POLL_INTERVAL = 5         # 轮询间隔（秒）
# 阿里云通义千问模型配置
QIANWEN_API_KEY=os.getenv("QIANWEN_API_KEY")
QIANWEN_API_URL=os.getenv("QIANWEN_API_URL")  # 多模态API地址

# 屏幕截图配置
MONITOR_NUM = 1  # 主显示器编号（通常为1）
SCREENSHOT_DELAY = 0.1  # 截图前延迟（秒），确保VLC刷新
# 区域截图设置 - 只截取屏幕中间矩形区域
ENABLE_REGION_CAPTURE = True  # 是否启用区域截图
REGION_WIDTH = 2000   # 截取区域宽度//2500
REGION_HEIGHT = 1200  # 截取区域高度//1600
REGION_OFFSET_X = 80  # 水平偏移量（正数向右偏移）
REGION_OFFSET_Y = 0  # 垂直偏移量（正数向下偏移）

# 串口配置
SERIAL_PORT = 'COM21'           # 串口号，Windows 下是 COMx
SERIAL_BAUD_RATE = 115200       # 波特率
SERIAL_TIMEOUT = 0.5            # 读取超时时间（秒）

# 车辆检测状态配置
DETECTION_TIMEOUT = 0.5         # 检测状态保持时间（秒）
COMMANDS = [
    "cd /userdata/",
    "./ohos_Ebike_demo4 1"
]
PATTERN = re.compile(r'Detected number of boxes: (\d+)')
# ==============================================================

# 全局变量
SCREENSHOT_READY = True  # 截图功能就绪状态
SERVER_IP = None
UPLOAD_QUEUE = queue.Queue()  # 图片上传队列
MONITOR_INFO = None  # 显示器信息缓存

# 车辆检测状态变量
current_status = "未检测到车辆"
last_detection_time = 0
status_lock = threading.Lock()
stop_event = threading.Event()

# 分析结果相关变量
analysis_queue = queue.Queue()  # 分析结果队列
current_analysis_id = 0  # 当前分析ID
analysis_lock = threading.Lock()  # 分析结果锁

# 初始化Flask应用
app = Flask(__name__)
CORS(app)  # 允许跨域请求

def get_local_ip():
    """获取本机局域网IP地址"""
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("8.8.8.8", 80))
        ip = s.getsockname()[0]
        s.close()
        return ip
    except:
        return "127.0.0.1"

def create_save_folder():
    """创建截图保存目录"""
    if SAVE_TO_DISK and not os.path.exists(SAVE_FOLDER):
        try:
            os.makedirs(SAVE_FOLDER)
            print(f"创建截图目录: {SAVE_FOLDER}")
            return True
        except Exception as e:
            print(f"无法创建目录 {SAVE_FOLDER}: {str(e)}")
            return False
    return True

def upload_image(image_path):
    """上传图片到服务器（后台线程执行）"""
    result = {
        "success": False,
        "filename": None,
        "status": "error",
        "degrees": [],  # 改为角度数组
        "messages": "未完成上传"
    }
    
    start_time = time.perf_counter()
    
    try:
        print(f"开始上传图片: {image_path}")
        with open(image_path, "rb") as img_file:
            encoded_image = base64.b64encode(img_file.read()).decode("utf-8")
        
        payload = {"image": f"data:image/jpeg;base64,{encoded_image}"}
        response = requests.post(UPLOAD_URL, json=payload, timeout=30)
        response.raise_for_status()
        
        response_data = response.json()
        filename = response_data.get("filename")
        
        if not filename:
            result["message"] = f"上传失败: {response_data.get('error', '未知错误')}"
            print(result["message"])
            return result
        
        result["filename"] = filename
        print(f"图片上传成功，文件名: {filename}")
        
        # 轮询处理状态
        status = "processing"
        attempts = 0
        
        while status == "processing" and attempts < MAX_POLL_ATTEMPTS:
            time.sleep(POLL_INTERVAL)
            try:
                status_url = STATUS_URL_TEMPLATE.format(filename)
                status_response = requests.get(status_url, timeout=10)
                status_response.raise_for_status()
                status_data = status_response.json()
                status = status_data.get("status", "unknown")
                
                print(f"轮询状态 [{attempts+1}/{MAX_POLL_ATTEMPTS}]: {status}")
                
                if status == "completed":
                    result["status"] = "completed"
                    
                    # 处理单角度或多角度情况
                    if "degrees" in status_data:  # 多车情况
                        result["degrees"] = status_data["degrees"]
                        result["message"] = f"处理完成: 检测到{len(status_data['degrees'])}辆车"
                    elif "degree" in status_data:  # 单角度兼容
                        result["degrees"] = [status_data["degree"]]
                        result["message"] = f"处理完成: 角度={status_data['degree']}"
                    else:
                        result["message"] = "处理完成但无角度数据"
                    
                    result["success"] = True
                    break
                elif status == "error":
                    result["status"] = "error"
                    error_msg = status_data.get("error") or status_data.get("message")
                    result["message"] = f"处理失败: {error_msg}"
                    break
                    
            except Exception as e:
                print(f"状态查询出错: {str(e)}")
                result["message"] = f"状态查询异常: {str(e)}"
                
            attempts += 1
        
        # 检查是否超时
        if status == "processing":
            result["status"] = "timeout"
            result["message"] = f"处理超时: 超过{MAX_POLL_ATTEMPTS * POLL_INTERVAL}秒未完成"
    
    except Exception as e:
        result["message"] = f"上传过程中出错: {str(e)}"
        print(result["message"])
    
    # 计算总耗时
    total_time = time.perf_counter() - start_time
    minutes, seconds = divmod(total_time, 60)
    result["processing_time"] = f"{int(minutes)}分{int(seconds)}秒"
    
    print(f"图片处理结果: {result['message']}, 总耗时: {result['processing_time']}")
    return result

def analyze_parking_with_multimodal(image_path, degrees, analysis_id):
    """使用多模态模型分析停车行为 - 支持多车角度"""
    try:
        # 确保输入是列表格式
        if not isinstance(degrees, list):
            degrees = [degrees]
        
        # 确保所有角度都是浮点数
        angle_values = []
        for deg in degrees:
            if isinstance(deg, (list, tuple)):
                # 处理嵌套列表的情况
                angle_values.extend([float(d) for d in deg])
            else:
                angle_values.append(float(deg))
        
        # 如果没有有效角度，使用默认值0
        if not angle_values:
            angle_values = [0.0]
            print("警告：未找到有效角度，使用默认值0")
        
        # 读取图片并转换为base64
        with open(image_path, "rb") as img_file:
            image_data = img_file.read()
            base64_image = base64.b64encode(image_data).decode('utf-8')
        
        # 构建多车问题描述
        vehicle_descriptions = []
        for i, angle in enumerate(angle_values, 1):
            if angle > 30:
                vehicle_descriptions.append(f"第{i}辆车倾斜角度为{angle:.1f}度（超过30度阈值），不合规")
            else:
                vehicle_descriptions.append(f"第{i}辆车倾斜角度为{angle:.1f}度（符合≤30度标准），合规")
        
        # 组合问题描述
        vehicles_desc = "；".join(vehicle_descriptions)
        question = f"图片中停放了{len(angle_values)}辆电动车，情况如下：{vehicles_desc}。请你分析图片环境，分别解释每一辆车为什么合规或不合规，并给出原因（不超过200字），每一辆车的分析为一段，注意不要用markdown形式呈现，以段落形式呈现，不要用分论点。"
        
        # 构建多模态请求
        headers = {
            "Content-Type": "application/json",
            "Authorization": f"Bearer {QIANWEN_API_KEY}"
        }
        
        payload = {
            "model": "qwen-vl-plus",  # 使用多模态模型
            "input": {
                "messages": [
                    {
                        "role": "user",
                        "content": [
                            {"image": f"data:image/jpeg;base64,{base64_image}"},
                            {"text": question}
                        ]
                    }
                ]
            },
            "parameters": {
                "temperature": 0.2,
                "top_p": 0.8
            }
        }
        
        # 发送请求
        print(f"询问多模态模型: {question}")
        response = requests.post(QIANWEN_API_URL, headers=headers, json=payload, timeout=60)
        response.raise_for_status()
        
        response_data = response.json()
        
        # 解析响应
        if "output" in response_data and "choices" in response_data["output"]:
            # 提取模型生成的文本
            raw_content = response_data["output"]["choices"][0]["message"]["content"]
            
            # 尝试解析可能的结构化响应
            if isinstance(raw_content, str) and raw_content.startswith('[{'):  # 处理列表结构
                try:
                    content_list = eval(raw_content)  # 将字符串转换为列表
                    if isinstance(content_list, list) and len(content_list) > 0:
                        # 提取第一个元素的 'text' 字段
                        analysis_text = content_list[0].get('text', '')
                    else:
                        analysis_text = raw_content
                except:
                    analysis_text = raw_content
            elif isinstance(raw_content, dict):  # 处理字典结构
                analysis_text = raw_content.get('text', '')
            else:
                analysis_text = raw_content
                
            print(f"多模态模型回答: {analysis_text}")
            
            # 创建分析结果对象 - 支持多车
            analysis_result = {
                "id": analysis_id,
                "vehicles": [
                    {
                        "angle": angle,
                        "is_proper": angle <= 30,
                        "description": desc
                    } for angle, desc in zip(angle_values, vehicle_descriptions)
                ],
                "total_vehicles": len(angle_values),
                "all_proper": all(angle <= 30 for angle in angle_values),
                "analysis": analysis_text,  # 使用提取后的文本
                "timestamp": datetime.now().strftime("%Y-%m-%d %H:%M:%S")
            }
            
            # 将结果放入队列
            with analysis_lock:
                analysis_queue.put(analysis_result)
                print(f"分析结果已加入队列 (ID: {analysis_id})")
            
            return analysis_result
        else:
            print(f"多模态模型响应格式异常: {response_data}")
            return None
    
    except Exception as e:
        print(f"多模态模型分析失败: {str(e)}")
        return None

def upload_worker():
    """上传队列处理线程 - 使用多模态模型分析"""
    global current_analysis_id
    
    while not stop_event.is_set():
        try:
            item = UPLOAD_QUEUE.get(timeout=1)
            if not item:
                continue
                
            image_path, analysis_id = item
            result = upload_image(image_path)  # 获取上传结果
            print(f"图片处理结果: {result['message']}")
            
            # 如果上传成功且有角度值，使用多模态模型分析
            if result['success'] and result.get('degrees') is not None:
                # 检查是否是最新请求
                if analysis_id == current_analysis_id:
                    analysis_result = analyze_parking_with_multimodal(
                        image_path, 
                        result['degrees'],  # 传递角度数组
                        analysis_id
                    )
                    if analysis_result:
                        print(f"多模态分析完成(ID:{analysis_id}): {analysis_result['analysis'][:50]}...")
                else:
                    print(f"跳过过期分析(ID:{analysis_id})")
            
            UPLOAD_QUEUE.task_done()
        except queue.Empty:
            continue
    print("图片上传线程已停止")

def update_status(new_status):
    """更新检测状态"""
    global current_status, last_detection_time
    with status_lock:
        current_status = new_status
        last_detection_time = time.time()
        print(f"状态更新: {current_status}")

def status_monitor():
    """状态监控线程，超时后自动恢复未检测状态"""
    global current_status
    while not stop_event.is_set():
        # 检查是否超时
        with status_lock:
            if current_status == "检测到车辆" and time.time() - last_detection_time > DETECTION_TIMEOUT:
                current_status = "未检测到车辆"
                print(f"状态超时重置: {current_status}")
        time.sleep(1)
    print("状态监控线程已停止")

def uart_thread():
    """串口通信线程"""
    global stop_event
    
    print(f"尝试连接到串口 {SERIAL_PORT}，波特率 {SERIAL_BAUD_RATE}")
    
    try:
        # 打开串口
        with serial.Serial(SERIAL_PORT, SERIAL_BAUD_RATE, timeout=SERIAL_TIMEOUT) as ser:
            print(f"串口连接成功")
            
            # 启动3516
            for cmd in COMMANDS:
                print(f"发送命令: {cmd}")
                ser.write((cmd + '\n').encode('utf-8'))
                time.sleep(0.5)  # 等待命令处理
            
            # 主循环处理串口数据
            while not stop_event.is_set():
                if ser.in_waiting > 0:
                    try:
                        line = ser.readline().decode('utf-8', errors='replace').strip()
                        print("接收:", line)

                        # 方法1: 关键词匹配
                        if "Detected number of boxes" in line:
                            try:
                                # 提取数字部分
                                parts = line.split(":")
                                if len(parts) > 1:
                                    n_str = parts[1].strip()
                                    n = int(n_str)
                                    print(f"关键词匹配: 车辆框数量={n}")
                                    
                                    # 更新状态
                                    update_status("检测到车辆" if n > 0 else "未检测到车辆")
                                else:
                                    print(f"格式错误，无法解析: {line}")
                            except ValueError:
                                print(f"无效的数字格式: {line}")
                        
                        # 方法2: 正则表达式匹配
                        match = PATTERN.search(line)
                        if match:
                            try:
                                n = int(match.group(1))
                                print(f"正则匹配: 车辆框数量={n}")
                                
                                # 更新状态
                                update_status("检测到车辆" if n > 0 else "未检测到车辆")
                            except ValueError:
                                print(f"无效的检测数量: {match.group(1)}")
                    
                    except Exception as e:
                        print(f"处理串口数据时出错: {str(e)}")
                else:
                    # 短暂休眠避免CPU占用过高
                    time.sleep(0.1)
                    
    except Exception as e:
        print(f"串口线程异常: {str(e)}")
    finally:
        print("串口线程已停止")
        # 尝试发送终止信号给开发板
        try:
            with serial.Serial(SERIAL_PORT, SERIAL_BAUD_RATE, timeout=1) as ser:
                ser.write(b'\x03')  # 发送Ctrl+C中断信号
                ser.write(b'exit\n')  # 发送退出命令
                print("已向开发板发送终止信号")
        except:
            pass

def calculate_region(monitor):
    """计算要截取的矩形区域"""
    # 获取显示器尺寸
    width = monitor["width"]
    height = monitor["height"]
    left = monitor["left"]
    top = monitor["top"]
    
    # 计算中心点
    center_x = left + width // 2
    center_y = top + height // 2
    
    # 计算区域起点
    region_left = center_x - REGION_WIDTH // 2 + REGION_OFFSET_X
    region_top = center_y - REGION_HEIGHT // 2 + REGION_OFFSET_Y
    
    # 确保区域在显示器范围内
    region_left = max(left, region_left)
    region_top = max(top, region_top)
    region_width = min(REGION_WIDTH, width - (region_left - left))
    region_height = min(REGION_HEIGHT, height - (region_top - top))
    
    return {
        "left": region_left,
        "top": region_top,
        "width": region_width,
        "height": region_height
    }

@app.route('/snapshot', methods=['GET'])
def handle_snapshot():
    """处理截图请求 - 支持区域截图"""
    global SCREENSHOT_READY, MONITOR_INFO, current_analysis_id
    
    if not SCREENSHOT_READY:
        return jsonify({
            "status": "error",
            "message": "截图功能未就绪"
        }), 503
    
    try:
        start_time = time.perf_counter()
        
        # 确保VLC有足够时间刷新画面
        time.sleep(SCREENSHOT_DELAY)
        
        # 使用mss库直接截取屏幕
        with mss.mss() as sct:
            # 获取显示器信息
            monitor = sct.monitors[MONITOR_NUM]
            MONITOR_INFO = monitor  # 更新缓存
            
            # 计算截图区域
            if ENABLE_REGION_CAPTURE:
                region = calculate_region(monitor)
                # 打印区域信息用于调试
                print(f"截图区域: 左上角({region['left']}, {region['top']}), "
                      f"宽度={region['width']}, 高度={region['height']}")
                screenshot = sct.grab(region)
            else:
                screenshot = sct.grab(monitor)
            
            # 转换为OpenCV格式
            frame = np.array(screenshot)
            frame = cv2.cvtColor(frame, cv2.COLOR_BGRA2BGR)
        
        # 获取当前时间戳用于文件名
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S_%f")[:-3]  # 包含毫秒
        filename = f"snapshot_{timestamp}.jpg"
        save_path = os.path.join(SAVE_FOLDER, filename) if SAVE_TO_DISK else None
        
        # 调整图像大小以减少传输数据量
        height, width = frame.shape[:2]
        max_size = 1024
        if max(height, width) > max_size:
            scale = max_size / max(height, width)
            resized_frame = cv2.resize(frame, (int(width * scale), int(height * scale)))
        else:
            resized_frame = frame
        
        # 转换图像为JPEG格式
        _, buffer = cv2.imencode('.jpg', resized_frame, [cv2.IMWRITE_JPEG_QUALITY, 85])
        
        # 生成唯一分析ID
        with analysis_lock:
            current_analysis_id += 1
            analysis_id = current_analysis_id
            print(f"新截图请求生成分析ID: {analysis_id}")
        
        # 保存截图到本地
        if SAVE_TO_DISK:
            try:
                with open(save_path, "wb") as f:
                    f.write(buffer)
                print(f"截图已保存到: {save_path}")
                
                # 添加到上传队列（包含分析ID）
                UPLOAD_QUEUE.put((save_path, analysis_id))
            except Exception as e:
                print(f"保存截图失败: {str(e)}")
        
        # 转换为Base64字符串
        img_base64 = base64.b64encode(buffer).decode('utf-8')
        
        # 计算处理时间
        proc_time = (time.perf_counter() - start_time) * 1000
        
        # 返回结果（包含分析ID）
        return jsonify({
            "status": "success",
            "image": f"data:image/jpeg;base64,{img_base64}",
            "timestamp": timestamp,
            "analysis_id": analysis_id,  # 新增分析ID
            "processing_time": f"{proc_time:.2f}ms",
            "save_path": save_path if SAVE_TO_DISK else "未保存到本地",
            "region_capture": ENABLE_REGION_CAPTURE
        })
    
    except Exception as e:
        return jsonify({
            "status": "error",
            "message": f"截图处理失败: {str(e)}"
        }), 500

@app.route('/last_analysis', methods=['GET'])
def get_last_analysis():
    """获取最后一次停车行为分析结果 - 支持ID过滤"""
    # 从查询参数获取analysis_id
    request_id = request.args.get('id', type=int, default=0)
    print(f"获取分析结果请求 (ID: {request_id})")
    
    # 检查队列中是否有匹配的结果
    result = None
    temp_queue = queue.Queue()
    
    # 遍历整个队列查找匹配项
    while not analysis_queue.empty():
        candidate = analysis_queue.get()
        if candidate['id'] == request_id:
            result = candidate
        else:
            # 将不匹配的项放回临时队列
            temp_queue.put(candidate)
    
    # 将临时队列中的项放回原队列
    while not temp_queue.empty():
        analysis_queue.put(temp_queue.get())
    
    if result:
        print(f"返回匹配的分析结果 (ID: {request_id})")
        return jsonify({
            "status": "success",
            "analysis": result
        })
    else:
        print(f"未找到匹配的分析结果 (ID: {request_id})")
        return jsonify({
            "status": "pending",
            "message": "分析结果尚未生成"
        }), 202

@app.route('/status', methods=['GET'])
def server_status():
    """服务器状态检查接口 - 添加分析结果状态"""
    global current_status, MONITOR_INFO
    
    monitor_info = {}
    
    if MONITOR_INFO:
        monitor_info = {
            "monitor_num": MONITOR_NUM,
            "width": MONITOR_INFO.get("width", 0),
            "height": MONITOR_INFO.get("height", 0),
            "region_enabled": ENABLE_REGION_CAPTURE,
            "region_width": REGION_WIDTH,
            "region_height": REGION_HEIGHT,
            "region_offset_x": REGION_OFFSET_X,
            "region_offset_y": REGION_OFFSET_Y
        }
    
    return jsonify({
        "status": "running",
        "screenshot_ready": SCREENSHOT_READY,
        "vehicle_status": current_status,
        "server_ip": SERVER_IP,
        "server_port": SERVER_PORT,
        "rtsp_url": RTSP_URL,
        "save_folder": SAVE_FOLDER,
        "save_enabled": SAVE_TO_DISK,
        "upload_queue_size": UPLOAD_QUEUE.qsize(),
        "timestamp": datetime.now().strftime("%Y-%m-%d %H:%M:%S"),
        "monitor_info": monitor_info,
        "analysis_id": current_analysis_id,  # 当前分析ID
        "analysis_queue_size": analysis_queue.qsize()
    })

def print_welcome():
    """打印欢迎信息和访问地址 - 新增分析接口信息"""
    print("\n" + "=" * 60)
    print(f"海思HI3516视频流与车辆检测服务已启动!")
    print(f"访问地址: http://{SERVER_IP}:{SERVER_PORT}/snapshot")
    print(f"车辆状态查询: http://{SERVER_IP}:{SERVER_PORT}/status")
    print(f"停车分析查询: http://{SERVER_IP}:{SERVER_PORT}/last_analysis")
    print(f"截图保存目录: {SAVE_FOLDER}" if SAVE_TO_DISK else "截图保存: 已禁用")
    print(f"图片上传地址: {UPLOAD_URL}")
    print(f"通义千问多模态模型: qwen-vl-plus")
    print(f"串口配置: {SERIAL_PORT}@{SERIAL_BAUD_RATE}bps")
    print(f"屏幕截图配置: 显示器 {MONITOR_NUM}")
    print(f"当前分析ID: {current_analysis_id}")
    
    if ENABLE_REGION_CAPTURE:
        print(f"区域截图: 启用 ({REGION_WIDTH}x{REGION_HEIGHT}像素)")
        print(f"区域偏移: X={REGION_OFFSET_X}像素, Y={REGION_OFFSET_Y}像素")
    else:
        print("区域截图: 禁用")
    
    print("=" * 60)
    print("服务状态检查: http://{}:{}/status".format(SERVER_IP, SERVER_PORT))
    print("=" * 60 + "\n")

def cleanup():
    """程序退出时的清理工作"""
    print("\n正在停止所有线程...")
    stop_event.set()
    
    # 等待线程退出
    time.sleep(1)
    print("服务已安全停止")

if __name__ == "__main__":
    try:
        # 获取本机IP地址
        SERVER_IP = get_local_ip()
        
        # 创建保存目录
        create_save_folder()
        
        # 初始化屏幕截图
        try:
            with mss.mss() as sct:
                print(f"屏幕截图初始化成功，检测到 {len(sct.monitors)} 个显示器")
                print("显示器列表:", sct.monitors)
                
                # 缓存主显示器信息
                MONITOR_INFO = sct.monitors[MONITOR_NUM]
                print(f"主显示器信息: {MONITOR_INFO}")
                
                # 计算并显示区域截图信息
                if ENABLE_REGION_CAPTURE:
                    region = calculate_region(MONITOR_INFO)
                    print(f"区域截图位置: 左上角({region['left']}, {region['top']}), "
                          f"宽度={region['width']}, 高度={region['height']}")
            
            SCREENSHOT_READY = True
        except Exception as e:
            print(f"屏幕截图初始化失败: {str(e)}")
            SCREENSHOT_READY = False
        
        # 启动上传工作线程
        upload_thread = threading.Thread(target=upload_worker, daemon=True)
        upload_thread.start()
        
        # 启动状态监控线程
        status_thread = threading.Thread(target=status_monitor, daemon=True)
        status_thread.start()
        
        # 启动串口通信线程
        uart_thread = threading.Thread(target=uart_thread, daemon=True)
        uart_thread.start()
        
        # 打印欢迎信息
        print_welcome()
        
        # 启动Flask服务器
        app.run(host='0.0.0.0', port=SERVER_PORT, threaded=True)
        
    except KeyboardInterrupt:
        print("\n用户中断程序")
    except Exception as e:
        print(f"程序启动失败: {str(e)}")
    finally:
        cleanup()