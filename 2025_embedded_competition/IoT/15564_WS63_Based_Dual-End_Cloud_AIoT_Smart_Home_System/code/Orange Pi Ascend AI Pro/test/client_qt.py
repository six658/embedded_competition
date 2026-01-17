# -*- coding: gbk -*-
import socket
import os
import sys
import time
import subprocess
import wave
# 将虚拟环境的库路径插入到 sys.path 列表的开头
sys.path.insert(0, '/opt/opi_test/USBAudio/lhj_env/lib/python3.9/site-packages')
import librosa
import soundfile as sf
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

import numpy as np
import tensorflow as tf
from scipy import signal
from extract_bispectrum import polycoherence, plot_polycoherence

# IP地址存储路径
IP_FILE_PATH = "/opt/opi_test/USBAudio/QT_IP.txt"
# 配置服务器端口（需与 Qt 端一致）
SERVER_PORT = 5431

pcm_file = 'pcm/audio.pcm'
plot_save = "/opt/opi_test/USBAudio/png文件/lhj.png"
#SAVE_PATH = "/opt/opi_test/USBAudio/wav文件/received_file.wav"

wav_file = "/opt/opi_test/USBAudio/wav文件/received_file.wav"
wav_file_4s_first_2s = "/opt/opi_test/USBAudio/wav文件/lhj_first_2s.wav"
wav_file_4s_second_2s = "/opt/opi_test/USBAudio/wav文件/lhj_second_2s.wav"

# 以下是全局变量，在多个函数中会被使用，因此需要在全局作用域声明
lhj = None
ill = None
image_sent = False  # 图片发送标记
send_attempt = 0    # 发送尝试计数

def get_server_ip():
    """从文件中读取服务器IP地址，若文件不存在或读取失败则返回默认值"""
    default_ip = "192.168.43.42"  # 默认IP地址
    try:
        if os.path.exists(IP_FILE_PATH):
            with open(IP_FILE_PATH, 'r') as file:
                ip = file.read().strip()
                # 简单验证IP格式（可选）
                if ip.count('.') == 3 and all(part.isdigit() and 0 <= int(part) <= 255 for part in ip.split('.')):
                    return ip
        print(f"无法从{IP_FILE_PATH}获取有效IP，使用默认值: {default_ip}")
        return default_ip
    except Exception as e:
        print(f"读取IP文件时出错: {e}，使用默认值: {default_ip}")
        return default_ip


def split_wav(input_wav, output_wav1, output_wav2, split_time):
    """
    从输入的 WAV 文件中提取前 4 秒，然后将其分成两个 2 秒的 WAV 文件
    :param input_wav: 输入的 WAV 文件路径
    :param output_wav1: 第一个输出的 WAV 文件路径
    :param output_wav2: 第二个输出的 WAV 文件路径
    :param split_time: 分割时间（秒）
    """
    audio_data, fs = sf.read(input_wav)
    # 计算音频文件的时长（秒）
    duration = len(audio_data) / fs

    if duration < 4:
        print("音频文件时长小于 4 秒，不进行切割。")
        return 1

    # 计算前 4 秒的样本数
    samples_4s = int(fs * 4)
    audio_data_4s = audio_data[:samples_4s]
    # 计算 2 秒的样本数
    samples_2s = int(fs * 2)
    audio_data_2s_1 = audio_data_4s[:samples_2s]
    audio_data_2s_2 = audio_data_4s[samples_2s:samples_4s]
    # 将前 2 秒的音频数据写入第一个输出文件
    sf.write(output_wav1, audio_data_2s_1, fs)
    # 将后 2 秒的音频数据写入第二个输出文件
    sf.write(output_wav2, audio_data_2s_2, fs)
    return 2


def plot_signal(audio_data, title=None, save_path=None):
    total_num = len(audio_data) / (2500)
    fig = plt.figure(figsize=(12, 5), dpi=300)
    ax1 = fig.add_subplot(2, 1, 1)
    plt.plot(audio_data, linewidth=1)
    plt.title(title, fontsize=16)
    plt.tick_params(labelsize=12)
    plt.ylim([-1.2, 1.2])
    plt.grid()
    for j in range(int(total_num)):
        plt.vlines(j * 2500, -1.2, 1.2, color="red", linestyle='--', linewidth=1.1)

    ax2 = fig.add_subplot(2, 1, 2)
    plt.plot(audio_data, linewidth=1)
    for j in range(int(total_num)):
        plt.vlines(j * 2500 + 1250, -1.2, 1.2, color="green", linestyle='--', linewidth=1.1)
    plt.ylim([-1.2, 1.2])
    plt.grid()
    if save_path:
        plt.savefig(plot_save)
    else:
        plt.show()


# 数字滤波，滤掉杂音
def band_pass_filter(original_signal, order, fc1, fc2, fs):
    b, a = signal.butter(N=order, Wn=[2 * fc1 / fs, 2 * fc2 / fs], btype='bandpass')
    new_signal = signal.lfilter(b, a, original_signal)
    return new_signal




def pcm_to_wav(pcm_file, wav_file, channels, sample_width, sample_rate):
    """
    将PCM文件转换为WAV文件
    :param pcm_file: 输入的PCM文件路径
    :param wav_file: 输出的WAV文件路径
    :param channels: 声道数
    :param sample_width: 样本宽度（以字节为单位）
    :param sample_rate: 采样率
    """
    # 打开PCM文件，以二进制只读模式
    with open(pcm_file, 'rb') as pcmf:
        # 读取PCM数据
        pcm_data = pcmf.read()
    # 打开WAV文件，以二进制写入模式
    with wave.open(wav_file, 'wb') as wavf:
        # 设置WAV文件的参数
        wavf.setnchannels(channels)
        wavf.setsampwidth(sample_width)
        wavf.setframerate(sample_rate)
        # 将PCM数据写入WAV文件
        wavf.writeframes(pcm_data)


def record_audio():
    # 运行./main 程序进行音频录制
    try:
        subprocess.run(["./main"], check=True)
    except subprocess.CalledProcessError as e:
        print(f"Error running./main: {e}")
        return

###############################################################
def process_and_infer(audio_path, save_path, ill_list):
    global lhj, ill
    audio_data, fs = sf.read(audio_path)
    if len(audio_data.shape) == 2:
        audio_data = (audio_data[:, 0] + audio_data[:, 1]) / 2
    audio_data = band_pass_filter(audio_data, 2, 25, 400, fs)
    down_sample_audio_data = librosa.resample(audio_data, orig_sr=fs, target_sr=1000)
    down_sample_audio_data = down_sample_audio_data / np.max(np.abs(down_sample_audio_data))
    plot_signal(down_sample_audio_data, title='Electrocardiogram', save_path=save_path)

    ex_audio_data = down_sample_audio_data[:2500]
    freq1, freq2, bi_spectrum = polycoherence(
        ex_audio_data,
        nfft=1024,
        nperseg=256,
        noverlap=100,
        fs=1000,
        norm=None)
    bi_spectrum = np.array(abs(bi_spectrum))
    bi_spectrum = bi_spectrum.reshape((256, 256, 1))
    bi_spectrum = 255 * (bi_spectrum - np.min(bi_spectrum)) / (np.max(bi_spectrum) - np.min(bi_spectrum))
    dataset = np.array([bi_spectrum])
    dataset = dataset.astype('float32')

    try:
        interpreter2 = tf.lite.Interpreter(model_path='./model_2.tflite')
        interpreter2.allocate_tensors()
        input_details = interpreter2.get_input_details()
        output_details = interpreter2.get_output_details()
        interpreter2.set_tensor(input_details[0]['index'], dataset)
        interpreter2.invoke()
        output_data = interpreter2.get_tensor(output_details[0]['index'])[0]
        print(output_data)
        print(np.argmax(output_data))
        print()
        if np.argmax(output_data) == 0:
            print('normal')
            lhj = 0
            ill = 0
        else:
            print('abnormal')
            lhj = 1

        if lhj == 1:
            try:
                interpreter4 = tf.lite.Interpreter(model_path='./model_4.tflite')
                interpreter4.allocate_tensors()
                input_details4 = interpreter4.get_input_details()
                output_details4 = interpreter4.get_output_details()
                interpreter4.set_tensor(input_details4[0]['index'], dataset)
                interpreter4.invoke()
                output_data = interpreter4.get_tensor(output_details4[0]['index'])[0]
                print(output_data)
                print(np.argmax(output_data))
                print()

                if np.argmax(output_data) == 0:
                    ill = 1
                    print('AS主动脉瓣狭窄')
                elif np.argmax(output_data) == 1:
                    ill = 2
                    print('MS二尖瓣狭窄')
                elif np.argmax(output_data) == 2:
                    ill = 3
                    print('MR二尖瓣反流')
                elif np.argmax(output_data) == 3:
                    ill = 4
                    print('MVP二尖瓣脱垂')
            except Exception as e:
                print(f"Error occurred during model_4.tflite inference: {e}")
                ill = None
    except Exception as e:
        print(f"Error occurred during model_2.tflite inference: {e}")
        ill = None
    # 将 ill 的值添加到 ill_list 中
    ill_list.append(ill)


###############################################################

###################################################################
def ill_list_process():
    # 存储每次调用 process_and_infer 函数的 ill 值
    global lhj, ill
    ill_list = []

    if split_wav(wav_file, wav_file_4s_first_2s, wav_file_4s_second_2s, 2) == 1:
        print('AI诊断结果:')
        process_and_infer(wav_file, './png文件/audio.png', ill_list)

    if split_wav(wav_file, wav_file_4s_first_2s, wav_file_4s_second_2s, 2) == 2:
        print('AI第一次诊断结果:')
        process_and_infer(wav_file, './png文件/5s_audio.png', ill_list)
        print('AI第二次诊断结果:')
        process_and_infer(wav_file_4s_first_2s, './png文件/first_2s_audio.png', ill_list)
        print('AI第三次诊断结果:')
        process_and_infer(wav_file_4s_second_2s, './png文件/second_2s_audio.png', ill_list)
    return ill_list


##########################################

def get_diagnosis_result(ill_list):
    # 统计不同疾病的出现次数
    ill_counts = [0] * 5  # 存储 AS, MS, MR, MVP 和 None 的出现次数
    for ill_value in ill_list:
        if ill_value == 1:
            ill_counts[0] += 1
        elif ill_value == 2:
            ill_counts[1] += 1
        elif ill_value == 3:
            ill_counts[2] += 1
        elif ill_value == 4:
            ill_counts[3] += 1
        elif ill_value == 0:
            ill_counts[4] += 1

    # 找出出现次数最多的疾病
    max_count = max(ill_counts)
    final_diagnosis = None  # 初始化 final_diagnosis 为 None
    if max_count == 0:
        final_diagnosis = '未检测出疾病'
    else:
        index = ill_counts.index(max_count)
        if index == 0:
            final_diagnosis = '综合判断为 AS主动脉瓣狭窄'
        elif index == 1:
            final_diagnosis = '综合判断为 MS二尖瓣狭窄'
        elif index == 2:
            final_diagnosis = '综合判断为 MR二尖瓣反流'
        elif index == 3:
            final_diagnosis = '综合判断为 MVP二尖瓣脱垂'

    # 将诊断结果存储在文件中
    with open('./诊断结果/diagnosis_result.txt', 'w') as f:
        if final_diagnosis is None:
            final_diagnosis = "未检测出疾病"
        f.write(final_diagnosis)
    return final_diagnosis


#################################################################

def send_file(s, file_type, file_path):
    """通用文件发送函数，支持图片和文本文件"""
    if not os.path.exists(file_path):
        print(f"错误：文件不存在: {file_path}")
        return False
    
    try:
        # 获取文件大小
        file_size = os.path.getsize(file_path)
        
        # 发送文件头：{文件类型}|{文件大小}\n
        header = f"{file_type}|{file_size}\n"
        s.send(header.encode())
        print(f"已发送{file_type}文件头: {file_size} 字节")
        
        # 分块发送文件数据
        with open(file_path, 'rb') as file:
            chunk_size = 8192
            while True:
                chunk = file.read(chunk_size)
                if not chunk:
                    break
                s.send(chunk)
        print(f"{file_type}文件数据发送完成")
        return True
        
    except socket.error as se:
        print(f"Socket发送错误: {se}")
        return False
    except Exception as e:
        print(f"发送文件异常: {e}")
        return False


def send_diagnosis_result(s):
    """发送诊断结果文件"""
    return send_file(s, "text", './诊断结果/diagnosis_result.txt')


def send_plot_image(s):
    """发送图片文件"""
    
    return send_file(s, "image", './png文件/lhj.png')

        
def receive_file():
    """主接收处理函数"""
    global image_sent, send_attempt
    last_ip = ""
    while True:
        # 重置全局状态
        image_sent = False
        send_attempt = 0
        current_ip = get_server_ip()
        if current_ip != last_ip:
            last_ip = current_ip
            print(f"IP地址变更为: {current_ip}")
        
        try:
            with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
                s.settimeout(10)
                s.connect((current_ip, SERVER_PORT))
                print(f"已连接到服务器 {current_ip}:{SERVER_PORT}")
                
                while True:
                    try:
                        # 接收命令（以 \n 结尾）
                        command_data = b""
                        while True:
                            try:
                                data = s.recv(1)
                                if not data:  # 服务器关闭连接
                                    print("服务器关闭了连接，准备重新连接...")
                                    raise ConnectionResetError
                                command_data += data
                                if b"\n" in command_data:
                                    break
                            except socket.timeout:
                                print("接收超时，准备重新连接...")
                                raise  # 重新抛出异常，由外层处理
                        
                        command = command_data.decode().strip()
                        print(f"接收到命令: {command}")

                        # 处理命令
                        record_audio()
                        time.sleep(1)
                        channels = 2
                        sample_width = 2
                        sample_rate = 44100
                        pcm_to_wav(pcm_file, wav_file, channels, sample_width, sample_rate)
                        print("音频转化成功")
                        
                        # 处理音频并生成诊断
                        ill_list = ill_list_process()
                        final_diagnosis = get_diagnosis_result(ill_list)
                        print(f"\n诊断结果: {final_diagnosis}")
                        time.sleep(1)
                        
                        # 发送图片和诊断结果（按顺序发送）
                        send_plot_image(s)
                        time.sleep(1)
                        send_diagnosis_result(s)
                        
                    except socket.timeout:
                        print("接收超时，准备重新连接...")
                        break
                    except (ConnectionResetError, ConnectionAbortedError) as cre:
                        print(f"连接异常: {cre}，尝试重新连接...")
                        break
                    except Exception as e:
                        print(f"处理异常: {e}，继续等待...")
                        # 这里添加一些恢复逻辑，避免无限循环
                        time.sleep(1)
        
        except socket.timeout:
            print(f"连接超时，2秒后重试...")
            time.sleep(2)
        except ConnectionRefusedError:
            print(f"连接被拒绝，2秒后重试...")
            time.sleep(2)
        except Exception as e:
            print(f"系统异常: {e}，2秒后重试...")
            time.sleep(2)



if __name__ == "__main__":
    receive_file()