import select
import global_variable
import time
import gettianqi

import sys
sys.path.append(r'D:\Program Files (x86)\Python\Python38\Lib\site-packages')
import pyttsx3
from pydub import AudioSegment


def send_voice_file_to_banduan(filename, destination):
    """
发送音频文件到对应的板端
    :param filename: 要发送的音频文件的名称
    :param destination: 需要发送板端的用户名
    """
    print("test in send_voice_file_to_banduan")
    with open(filename, 'rb') as file:
        global_variable.users[str(destination)].send("play".encode())
        time.sleep(1)
        while True:
            chunk = file.read(1024)
            if not chunk:
                break
            global_variable.users[str(destination)].send(chunk)
            time.sleep(0.01)  # 单位为秒
    time.sleep(2)  # 必须大于2
    global_variable.users[str(destination)].send("end".encode())
    print("end")


# def vs1053_music(destination):
#     """
# 发送音频文件到板端播放，可以实现语音识别来控制，即用户process2来控制，把用户process1的按键控制功能去掉
#     :param destination: VS1053所在板端的用户名
#     """
#     print("music test in vs1053_music")
#     if destination in global_variable.users:  # 如果带有vs1053的板端正在连接的话
#         global_variable.users[str(destination)].send("play".encode())
#         time.sleep(1)
#         jianting = []
#         jianting.append(global_variable.users[str(destination)])
#         if 'process2' in global_variable.users:
#             jianting.append(global_variable.users[str('process2')])
#         print(jianting)
#         with open('./music/music1.mp3', 'rb') as file:
#             data1 = 0
#             while True:
#                 # 如果接收到停止播放信号则停止播放
#                 readable1, writable1, errored1 = select.select(global_variable.client_sockets, [], [], 0)
#                 for sock in readable1:
#                     data1 = sock.recv(1024)
#                     print(data1)
#                 if data1 == b'tingzhi':
#                     break
#                 # 否则发送文件到板端播放
#                 chunk = file.read(1024)
#                 if not chunk:
#                     break
#                 # 处理每个512字节的数据
#                 # client_sockets[0].send(chunk)
#                 global_variable.users[str(destination)].send(chunk)
#                 time.sleep(0.01)  # 单位为秒
#         time.sleep(2)  # 必须大于2
#         global_variable.users[str(destination)].send("end".encode())
#         print("end in vs1053_music")
#     else:
#         print("process1 没有在线 in vs1053_music")


import os
def vs1053_music(destination):
    """
发送音频文件到板端播放，可以实现语音识别来控制，即用户process2来控制，把用户process1的按键控制功能去掉
    :param destination: VS1053所在板端的用户名
    """
    if destination in global_variable.users:  # 如果带有vs1053的板端正在连接的话
        print("music test in vs1053_music")
        jianting = []
        jianting.append(global_variable.users[str(destination)])
        if 'process2' in global_variable.users:
            jianting.append(global_variable.users[str('process2')])
        print(jianting)
        break_flag = 0
        for filename in os.listdir("./music"):
            filepath = os.path.join("./music", filename)
            if os.path.isfile(filepath):
                global_variable.users[str(destination)].send("play".encode())
                time.sleep(1)
                with open('./music/music1.mp3', 'rb') as file:
                    data1 = 0
                    while True:
                        # 如果接收到停止播放信号则停止播放
                        readable1, writable1, errored1 = select.select(global_variable.client_sockets, [], [], 0)
                        for sock in readable1:
                            data1 = sock.recv(1024)
                            print(data1)
                        if data1 == b'tingzhi':
                            break_flag = 1
                            break
                        # 否则发送文件到板端播放
                        chunk = file.read(1024)
                        if not chunk:
                            break
                        # 处理每个512字节的数据
                        # client_sockets[0].send(chunk)
                        global_variable.users[str(destination)].send(chunk)
                        time.sleep(0.01)  # 单位为秒
                time.sleep(2)  # 必须大于2
                global_variable.users[str(destination)].send("end".encode())
                print("end in vs1053_music")
            if break_flag == 1:
                break
    else:
        print("process1 没有在线 in vs1053_music")



def vs1053_send(destination):
    """
接收板端录制的语音文件、接收到hello.wav开始进入这个函数，接收到end退出这个函数
    :param destination: 板端的用户名
    """
    print("receive vs1053 voice in vs1053_send")
    jianting = []
    jianting.append(global_variable.users[str(destination)])
    print(jianting)
    filename = f'./banduan_voice/banduan{global_variable.banduan_file_count}.wav'
    with open(filename, 'wb') as f1:
        data1 = None  # 将 data1 初始化为 None
        print("file open")
        while True:
            readable1, writable1, errored1 = select.select(jianting, [], [], 0)
            # readable1, writable1, errored1 = select.select(global_variable.client_sockets, [], [], 0)
            for sock in readable1:
                data1 = sock.recv(1024)
                if data1 == b'end':  # 接收到这个表示板端发送录制的语音文件结束
                    f1.close()
                    global_variable.banduan_file_count += 1  # 小程序发送过来的音频文件数据加一
                    print("file close")
                    break
                else:
                    print(data1)
                    f1.write(data1)
                    print("write vidio")
            if data1 == b'end':
                break
    print("receive the voice banduan end in vs1053_send")


def voice_control_vs1053_send(destination):
    """
接收板端录制的语音文件、接收到hello.wav开始进入这个函数，接收到end退出这个函数
    :param destination: 板端的用户名
    """
    time.sleep(2)
    print("receive vs1053 voice in voice_control_vs1053_send")
    global_variable.users[str(destination)].send("luzhi".encode())
    time.sleep(1)
    jianting = []
    jianting.append(global_variable.users[str(destination)])
    print(jianting)
    filename = f'./banduan_voice/banduan{global_variable.banduan_file_count}.wav'
    with open(filename, 'wb') as f1:
        data1 = None  # 将 data1 初始化为 None
        print("file open")
        while True:
            readable1, writable1, errored1 = select.select(jianting, [], [], 0)
            # readable1, writable1, errored1 = select.select(global_variable.client_sockets, [], [], 0)
            for sock in readable1:
                data1 = sock.recv(1024)
                if data1 == b'end':  # 接收到这个表示板端发送录制的语音文件结束
                    f1.close()
                    global_variable.banduan_file_count += 1  # 小程序发送过来的音频文件数据加一
                    print("file close")
                    break
                else:
                    print(data1)
                    f1.write(data1)
                    print("write vidio")
            if data1 == b'end':
                break
    print("receive the voice banduan end in voice_control_vs1053_send")



def xiaochengxu_send(destination):
    """
接收小程发送过来的音频文，存放到目录xiaochengxu_voice底下，接收到start开始进入这个函数，接收到ok退出这个函数
    :param destination:小程序的用户名
    """
    print("receive xiaochengxu voice in xiaochengxu_send")
    jianting = []
    jianting.append(global_variable.users[str(destination)])
    print(jianting)
    filename = f'./xiaochengxu_voice/xiaochengxu{global_variable.xiaoxu_file_count}.wav'
    test = f'./xiaochengxu_voice/xiaochengxu{global_variable.xiaoxu_file_count}.wav'
    print(test)
    # with open('./xiaochengxu_voice/test.wav', 'wb') as f:
    with open(filename, 'wb') as f:
        data1 = None  # 将 data1 初始化为 None
        print("file open in xiaochengxu_send")
        f.truncate()
        while True:
            # readable1, writable1, errored1 = select.select(jianting, [], [], 0)
            readable1, writable1, errored1 = select.select(global_variable.client_sockets, [], [], 0)
            for sock in readable1:
                data1 = sock.recv(1024)
                if data1 == b'ok':
                    f.close()
                    global_variable.xiaoxu_file_count += 1  # 小程序发送过来的音频文件数据加一
                    # 需要测试下结果
                    audio = AudioSegment.from_file(filename)
                    modified_audio = audio + 20  # 设置音量
                    modified_audio.export(filename, format="mp3")
                    print("file close")
                    break
                else:
                    print(data1)
                    f.write(data1)
                    print("write video")
            if data1 == b'ok':
                break
    print("receive the xiaochengxu voice end in xiaochengxu_send")


def xiaochengxu_receive(destination):
    """
小程序接收服务器发送过去的音频文件，注意这个函数是需要在while里面不断查询的
    :param destination: 小程序的用户名
    """
    if destination in global_variable.users:  # 如果小程序正在连接状态中，则接下来判断是否有新语音未发送到小程序中
        print("test in send voice to xiaochengxu in xiaochengxu_receive")
        if global_variable.banduan_file_count - global_variable.banduan_to_xiaochengxu_file_count > 1:  # 是板端发送的音频文件的数据为（banduan_file_count-1）
            print("begain send voice to xiaochengxu in xiaochengxu_receive")
            while global_variable.banduan_to_xiaochengxu_file_count < global_variable.banduan_file_count - 1:
                global_variable.banduan_to_xiaochengxu_file_count += 1  # 记住加一再进行发送语音的操作
                print(global_variable.banduan_to_xiaochengxu_file_count)
                # 开始发送语音到小程序上
                filename = f'./banduan_voice/banduan{global_variable.banduan_to_xiaochengxu_file_count}.wav'
                print(filename)
                filetime = global_variable.get_file_time(filename)
                with open(filename, 'rb') as file:
                    global_variable.users[str(destination)].send("recorder".encode())  # 先发送一个数据告诉小程序我要发送音频文件了
                    time.sleep(1)
                    global_variable.users[str(destination)].send(filetime.encode())  # 发送文件的修改时间
                    time.sleep(1)
                    while True:
                        chunk = file.read(1024)
                        if not chunk:
                            break
                        global_variable.users[str(destination)].send(chunk)
                        time.sleep(0.01)  # 单位为秒
                time.sleep(1)
                global_variable.users[str(destination)].send("end".encode())
                print("send voice to xiaochengxu end in xiaochengxu_receive")
            print("banduan_to_xiaochengxu_file_count：", global_variable.banduan_to_xiaochengxu_file_count)
            print("banduan_file_count：", global_variable.banduan_file_count)
    else:
        print("小程序没有在线 in xiaochengxu_receive")


def bandduan_chaxuan_voice(destination):
    """
接收用户process2发送过来的查询是否有小程序发送过来的语音文件的命令，如有新消息直接连续播放，指定播放完成，如果没有新语音消息则播放提示语音
    """
    if destination in global_variable.users:  # 如果用户process1已经在连接了
        print("process1 online in bandduan_chaxuan_voice")
        if global_variable.xiaoxu_to_banduan_file_count < global_variable.xiaoxu_file_count - 1:  #如果有新消息
            print("in bandduan_chaxuan_voice")
            while global_variable.xiaoxu_to_banduan_file_count < global_variable.xiaoxu_file_count - 1:
                global_variable.xiaoxu_to_banduan_file_count += 1  # 记住加一再进行发送语音的操作
                print(global_variable.xiaoxu_to_banduan_file_count)
                filename = f'./xiaochengxu_voice/xiaochengxu{global_variable.xiaoxu_to_banduan_file_count}.wav'
                print(filename)
                send_voice_file_to_banduan(filename, destination)  # 发送音频文件到板端的接口函数
        else:
            print("boardcast tishi voice inbandduan_chaxuan_voice")
            text = "您没有收到新的语音消息"
            global_variable.engine.save_to_file(text, './temp_voice/output.mp3')  # 设置采样率为48000，比特率为256
            global_variable.engine.runAndWait()
            audio = AudioSegment.from_file('./temp_voice/output.mp3')
            modified_audio = audio + 10
            modified_audio.export("./temp_voice/highoutput.mp3", format="mp3")
            send_voice_file_to_banduan("./temp_voice/highoutput.mp3", destination)  # 发送音频文件到板端的接口函数
    else:
        print("process1 没有连接 in bandduan_chaxuan_voice")


def banduan_bo_previous_voice(destination):
    """
此函数将根据xiaoxu_to_banduan_file_count-1来播放语音文件，如果没有上一条了则播放相关的提示语音
    :param destination: process1的用户名
    """
    if destination in global_variable.users:  # 如果用户process1已经在连接了
        print("test in banduan_bo_previous_voice")
        if global_variable.xiaoxu_to_banduan_file_count > 1:  # 即还有语音文件 即后面xiaoxu_to_banduan_file_count最小值为1
            global_variable.xiaoxu_to_banduan_file_count -= 1
            print(global_variable.xiaoxu_to_banduan_file_count)
            filename = f'./xiaochengxu_voice/xiaochengxu{global_variable.xiaoxu_to_banduan_file_count}.wav'
            print(filename)
            send_voice_file_to_banduan(filename, destination)  # 发送音频文件到板端的接口函数
        else:
            print("boardcast tishi voice inbanduan_bo_previous_voice")
            text = "这已经是最早的语音消息了"
            gettianqi.shengcheng_voice(text, './temp_voice/output.mp3', "./temp_voice/highoutput.mp3")  # 生成语音文件
            send_voice_file_to_banduan("./temp_voice/highoutput.mp3", destination)  # 发送音频文件到板端的接口函数
    else:
        print("process1 没有连接 in banduan_bo_previous_voice")


def banduan_bo_next_voice(destination):
    """
此函数将根据xiaoxu_to_banduan_file_count+1来播放语音文件，如果没有上一条了则播放相关的提示语音
    :param destination: process1用户名
    """
    if destination in global_variable.users:  # 如果用户process1已经在连接了
        print("test in banduan_bo_next_voice")
        if global_variable.xiaoxu_to_banduan_file_count < global_variable.xiaoxu_file_count - 1:  # 如果还有下一条消息
            global_variable.xiaoxu_to_banduan_file_count += 1
            print(global_variable.xiaoxu_to_banduan_file_count)
            filename = f'./xiaochengxu_voice/xiaochengxu{global_variable.xiaoxu_to_banduan_file_count}.wav'
            print(filename)
            send_voice_file_to_banduan(filename, destination)  # 发送音频文件到板端的接口函数
        else:
            print("boardcast tishi voice in banduan_bo_next_voice")
            text = "这已经是最新的语音消息了"
            gettianqi.shengcheng_voice(text, './temp_voice/output.mp3', "./temp_voice/highoutput.mp3")  # 生成语音文件
            send_voice_file_to_banduan("./temp_voice/highoutput.mp3", destination)  # 发送音频文件到板端的接口函数
    else:
        print("process1 没有连接 in banduan_bo_next_voice")


def banduan_bo_now_voice(destination):
    """
此函数将根据xiaoxu_to_banduan_file_count来播放语音文件
    :param destination: process1用户名
    """
    if destination in global_variable.users:  # 如果用户process1已经在连接了
        if global_variable.xiaoxu_file_count != 1:  # 表示服务器存放有小程序发送过来的语音文件
            if global_variable.xiaoxu_to_banduan_file_count != 0:  # 表示目前播放的语音文件的后缀不是0的情况，前面运行过后保证了xiaoxu_to_banduan_file_count最小为1
                print("test in banduan_bo_now_voice")
                print(global_variable.xiaoxu_to_banduan_file_count)
                filename = f'./xiaochengxu_voice/xiaochengxu{global_variable.xiaoxu_to_banduan_file_count}.wav'
                print(filename)
                send_voice_file_to_banduan(filename, destination)  # 发送音频文件到板端的接口函数
        else:
            print("boardcast tishi voice in banduan_bo_next_voice")
            text = "您目前没有收到任何语音消息"
            gettianqi.shengcheng_voice(text, './temp_voice/output.mp3', "./temp_voice/highoutput.mp3")  # 生成语音文件
            send_voice_file_to_banduan("./temp_voice/highoutput.mp3", destination)  # 发送音频文件到板端的接口函数
    else:
        print("process1 没有连接 in banduan_bo_now_voice")






