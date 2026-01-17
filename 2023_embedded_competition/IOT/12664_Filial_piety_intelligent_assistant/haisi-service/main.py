import socket
import select
import time
import datetime
import os

import tkinter
import tkinter.messagebox
import json
import tkinter.filedialog
from tkinter.scrolledtext import ScrolledText
import threading

import max30102
import global_variable
import vs1053
import gettianqi
import sys
sys.path.append(r'D:\Program Files (x86)\Python\Python38\Lib\site-packages')
import pyttsx3
import yaoxiang

# 定义服务器IP地址和端口号
SERVER_IP = ''
# SERVER_IP = '192.168.51.111'
SERVER_PORT = 5000

# 创建服务器socket对象并绑定IP地址和端口号
server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
server_socket.bind((SERVER_IP, SERVER_PORT))

# 设置最大连接数为5
server_socket.listen(5)

# # 创建空的客户端socket列表
# client_sockets = []
# users = {}


# def Connection_added():
# #     """
# # 对连接的客户端进行记录，及把连接客户端的用户名和socket组成键值对存放到字典users里面，而socket号又添加到client_sockets列表内，便于select使用
# #     """
# #     # 如果可读取的socket是服务器socket，则接受新连接
# #     client_socket, client_address = server_socket.accept()
# #     print(f'New connection from {client_address}')
# #     # 将新连接的客户端socket添加到列表中
# #     # 接收用户名
# #     print('receive the user name')
# #     user = client_socket.recv(1024)  # 接收用户名
# #     user = user.decode()
# #     print("link user is:", user)
# #     global_variable.client_sockets.append(client_socket)  # 把连接的客户端socket号存放到列表里面，用于select函数
# #     global_variable.users[str(user)] = client_socket  # 把连接的用户的socket用户名与socket号对应好，组成键值对存放到字典里面
# #     print(global_variable.users)
# #     print(global_variable.client_sockets)

def Connection_added():
    """
对连接的客户端进行记录，及把连接客户端的用户名和socket组成键值对存放到字典users里面，而socket号又添加到client_sockets列表内，便于select使用
    """
    # 如果可读取的socket是服务器socket，则接受新连接
    client_socket, client_address = server_socket.accept()
    print(f'New connection from {client_address}')
    # 将新连接的客户端socket添加到列表中
    # 接收用户名
    print('receive the user name')
    userdata = client_socket.recv(1024)  # 接收用户名
    userdata = userdata.decode()
    print(userdata)
    if ':' in userdata:
        username, password = userdata.split(':')
        print("连接用户为：", username)
        print("连接密码为：", password)
        if password == global_variable.PASSWORD:
            print("{0}连接成功".format(username))
            global_variable.client_sockets.append(client_socket)  # 把连接的客户端socket号存放到列表里面，用于select函数
            global_variable.users[str(username)] = client_socket  # 把连接的用户的socket用户名与socket号对应好，组成键值对存放到字典里面
            print(global_variable.users)
            print(global_variable.client_sockets)
        else:
            client_socket.close()
            print("密码不正确")
    else:
        client_socket.close()
        print("用户发送数据不正确")


def Connection_deletion(sock):
    """
当客户端断开链接时，把其对应的socket并从列表和字典中中删除
    :param sock: 需要删除的socket号
    """
    print(f'Connection closed by {sock.getpeername()}')
    sock.close()
    global_variable.client_sockets.remove(sock)  # 从列表中删除socket号
    # 从字典中删除对应的键值对
    value_to_remove = sock
    for key, value in list(global_variable.users.items()):
        if value == value_to_remove:
            global_variable.users.pop(key)
    print(global_variable.users)


# current_time = 0  # 存放当前的实时时间，只有时和分
def get_time():
    """
获取实时网络时间，存放到全局变量current_time里面
    """
    while True:
        now = datetime.datetime.now()
        global_variable.current_time = now.strftime("%H:%M")

thread = threading.Thread(target=get_time)
# 创建锁对象
lock = threading.Lock()
# 启动线程
thread.start()


def wenzi_to_voice_init():
    """
初始化语音转文字接口
    """
    global_variable.engine = pyttsx3.init()


print("begin to init wenzi_to_voice init")
wenzi_to_voice_init()  # 初始化化语音转文字接口，避免后面使用时等待太久
print("finish init wenzi_to_voice init")

while True:
    # 获取锁
    lock.acquire()
    try:
        # 使用select监听可读取的socket列表（包括服务器socket）
        readable, writable, errored = select.select([server_socket] + global_variable.client_sockets, [], [], 1)   # 最后一个参数为0实现了非阻塞，即不同等待时间

        for sock in readable:
            if sock is server_socket:
                Connection_added()  # 新客户端连接时进行一些操作
            else:  # 对接收到的数据进行判断后进行相应的处理
                # 否则，从已连接的客户端socket读取数据
                data = sock.recv(1024)
                if data:  # 接收到数据进行数据的处理--数据的判断及中转等
                    # 判断发送方，存储到destination
                    value_to_remove = sock
                    for key, value in list(global_variable.users.items()):
                        if value == value_to_remove:
                            destination = key
                    print("receive the data:", data)
                    if data.startswith(b"Heart"):  # 接收到板端的血氧数据后进行一定的处理及时把所有的血氧数据发送到小程序中
                        max30102.receive_banduan(data, 'app')  # 后面这个参数需要换成小程序的用户别名
                    elif data == b'ox_time':  # 接收血氧浓度的血氧定时时间
                        data1 = sock.recv(1024)
                        data1 = data1.decode()
                        global_variable.max30102_time = data1
                        print("max30102 time:", global_variable.max30102_time)
                    elif data == b'play':  # 板端请求读取语音文件 用于播放音乐
                        vs1053.vs1053_music("process1")
                        data = 'a'  # 相当于重新清空接收缓存data
                    elif data == b'hello.wav':  # 接收到这个表示板端准备发送录制的语音文件，即服务器接收板端发送过来的音频文件
                        vs1053.vs1053_send("process1")  # 先用这个代替，后面看下效果看是否改回原来的
                    elif data == b'voice control luzhi':    # 还没验证
                        vs1053.voice_control_vs1053_send("process1")
                    elif data == b'start':  # 接收小程序发送过来的音频文件
                        vs1053.xiaochengxu_send(destination)
                    elif data == b'get weather':  # 调用获取天气的API，并生成相应的天气提示播报语音文件
                        gettianqi.get_tianqi('process1')  # 获取天气信息并生成语音文件，考虑下是否需要加最高温度和最低温度的播报
                    elif data == b'weather forcast':  # 未来两天天气的查询，并生成相应的语音文件   板端未实现
                        gettianqi.weather_forcast("process1")  # 参数为语音文件丢到哪个用户去播放
                    elif data == b'voice chaxun':  # 板端查询是否有未读的语音文件
                        vs1053.bandduan_chaxuan_voice('process1')  # 有新语音立马播放
                    elif data == b'previous voice':  # 接收播放上一条语音的命令
                        vs1053.banduan_bo_previous_voice('process1')
                    elif data == b'next voice':  # 接收播放下一条语音的命令
                        vs1053.banduan_bo_next_voice('process1')
                    elif data == b'now voice':  # 接收当前语音的命令
                        vs1053.banduan_bo_now_voice('process1')
                    elif data == b'music':  # 接收小程序发送过来的下歌曲命令
                        data1 = sock.recv(1024)
                        print(data1)
                        data1 = data1.decode("utf-8")
                        print(data1)
                        global_variable.search_and_download_music(data1, 1)
                    elif data == b'medicine':  # 接收小程序发送过来的药品数据
                        medicine_message = sock.recv(1024)
                        medicine_message = medicine_message.decode()
                        yaoxiang.yao_reciive_shezhi_url_decode(medicine_message)
                    elif data == b'medicine_show':  # 准备发送药品的库存信息到小程序上
                        yaoxiang.yao_kucun_sendto_xiaochengxu('app')
                    elif data == b'remind':  # 接收小程序发送过来的定时取药信息
                        medicine_time_message = sock.recv(1024)
                        medicine_time_message = medicine_time_message.decode()
                        yaoxiang.yao_receive_dinshi_time(medicine_time_message)
                    elif data == b'qiuzhu':
                        data1 = "help"
                        global_variable.users["app"].send(data1.encode())
                        # global_variable.users["process1"].send(data1.encode())
                    elif data == b'cheshi':  # 测试用
                        # gettianqi.weather_jianche("process1")
                        gettianqi.test("process1")
                else:
                    # 否则，关闭客户端socket并从列表和字典中中删除
                    Connection_deletion(sock)
        vs1053.xiaochengxu_receive('app')
        print(global_variable.current_time)
        yaoxiang.yao_remind_banduan('process1')
    except ConnectionResetError:
        # 处理客户端非正常断开连接的异常
        Connection_deletion(sock)
    finally:
        lock.release()






