import datetime
import global_variable
import time

HeartRate = {}
Spo2 = {}


def send_xiaochengxu(destination):
    """
    #把服务器存储的血氧心率数据进行数据封包后发送到小程序中,封包格式为 2023-07-06 13:52:17;99（使用分号把时间和值隔开，再使用逗号把每个是啊金短的隔开
    :param destination:小程序socket号的别名，即开始连接时的用户名
    """
    # result = ', '.join([f'{key};{value}' for key, value in HeartRate.items()])
    # print("send to the xiaochengxu HeartRate data:", result)
    for key, value in HeartRate.items():
        result = f'{key};{value}'
        print("send to the xiaochengxu HeartRate data:", result)
        if destination in global_variable.users:  # 如果小程序正在连接，则发送数据到小程序上
            time.sleep(0.01)
            global_variable.users[str(destination)].send("heartrate".encode())
            time.sleep(0.01)
            global_variable.users[str(destination)].send(result.encode())
    time.sleep(0.5)
    global_variable.users[str(destination)].send("end".encode())
    # result = ', '.join([f'{key};{value}' for key, value in Spo2.items()])
    # print("send to the xiaochengxu Spo2 data:", result)
    for key, value in Spo2.items():
        result = f'{key};{value}'
        print("send to the xiaochengxu Spo2 data:", result)
        if destination in global_variable.users:
            time.sleep(0.01)
            global_variable.users[str(destination)].send("ox".encode())
            time.sleep(0.01)
            global_variable.users[str(destination)].send(result.encode())
    time.sleep(0.01)
    global_variable.users[str(destination)].send("end".encode())


def receive_banduan(data, destination):
    """
    #接收板端的血氧数据进行解包后保存 接收到的数据格式为 HeartRate:99,spo2:66
    :param destination: 小程序socket号的别名，即开始连接时的用户名
    :param data: 接收到的板端的原始数据包
    """
    print("test in max30102")
    data = data.decode()
    now = datetime.datetime.now()
    current_time = now.strftime("%Y-%m-%d %H:%M:%S")
    # 解包
    # 使用split()方法拆分字符串
    parts = data.split(",")
    # 遍历拆分后的部分
    count = 0
    for part in parts:
        # 使用split()方法拆分每个部分
        key_value = part.split(":")
        if count == 0:
            HeartRate[str(current_time)] = key_value[1]
        else:
            Spo2[str(current_time)] = key_value[1]
        count += 1
    send_xiaochengxu(destination)  # 封包并发送到小程序上


def receive_xiaochengxu(data):
    print("receive the data from xiaochengxu")

