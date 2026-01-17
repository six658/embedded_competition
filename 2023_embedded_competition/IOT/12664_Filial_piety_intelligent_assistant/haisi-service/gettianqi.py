import socket
import time
import json

import sys

import vs1053

sys.path.append(r'D:\Program Files (x86)\Python\Python38\Lib\site-packages')
import pyttsx3
from pydub import AudioSegment
import global_variable

def shengcheng_voice(text, temp_filename, outfilename):
    """
文字转语音，生成mp3语音文件
    :type engine: object
    :param text:需要生成语音的文字
    """
    global_variable.engine.save_to_file(text, temp_filename)  # 设置采样率为48000，比特率为256
    global_variable.engine.runAndWait()
    audio = AudioSegment.from_file(temp_filename)
    modified_audio = audio + 20  # 设置音量
    modified_audio.export(outfilename, format="mp3")


def get_tianqi(destination):
    if destination in global_variable.users:
        # 创建一个tcp/ip协议的套接字
        clientSocket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        # 创建一个udp/ip的套接字
        host = 'api.seniverse.com'
        port = 80
        buffer_size = 1024
        address = (host, port)
        # 开始连接服务器地址
        clientSocket.connect(address)

        rul = "GET https://api.seniverse.com/v3/weather/now.json?key=SXDxO4MIONcPLJWH7&location=ip&language=zh-Hans&unit=c\r\n\r\n"
        # 除了now.json之外，还有其他一些可以在请求中使用的选择。以下是一些常见的选项：
        # forecast.json：获取天气预报信息，包括未来几天的天气预测。
        # daily.json：获取每日天气摘要，包括最高温度、最低温度等信息。未来三天的天气信息
        # hourly.json：获取每小时的天气预报信息。
        # alarm.json：获取天气预警信息，如台风警报、暴雨警报等。
        # rul = "GET https://api.seniverse.com/v3/weather/daily.json?key=SXDxO4MIONcPLJWH7&location=ip&language=zh-Hans&unit=c\r\n\r\n"
        if clientSocket is None:
            print("无法连接当前的服务器！")
        else:
            print("已经连接服务器---> oK")
            clientSocket.send(rul.encode())
            time.sleep(0)
            # 接收服务器发送的数据
            data = clientSocket.recv(buffer_size)
            # 打印接收的数据
            print("接收服务器的数据为：{0}".format(str(data, encoding="utf8")))
            data = data.decode()
            data = json.loads(data)
            print(data)

            # 提取 "now" 字段的值
            now_data = data['results'][0]['now']
            print(now_data)
            if now_data['text'] == '晴':  # 后面改进为恶劣天气播报
                print("今天天气为晴天")

            text = "现在天气" + now_data['text'] + ",气温为" + now_data['temperature'] + "摄氏度"
            if now_data['text'] == "大雨":
                text = text + ",请注意做好防雨措施"
            elif now_data['text'] == "中雨":
                text = text + ",请注意做好防雨措施"
            elif now_data['text'] == "雷阵雨":
                text = text + ",请注意做好防雨措施"
            elif now_data['text'] == "阵雨":
                text = text + ",请注意做好防雨措施"
            if now_data['temperature'] == "30":
                text = text + ",请注意防暑降温"
            elif now_data['temperature'] == "31":
                text = text + ",请注意防暑降温"
            elif now_data['temperature'] == "32":
                text = text + ",请注意防暑降温"
            elif now_data['temperature'] == "33":
                text = text + ",请注意防暑降温"
            elif now_data['temperature'] == "34":
                text = text + ",请注意防暑降温"
            elif now_data['temperature'] == "35":
                text = text + ",请注意防暑降温"
            elif now_data['temperature'] == "36":
                text = text + ",请注意防暑降温"
            elif now_data['temperature'] == "37":
                text = text + ",请注意防暑降温"
            elif now_data['temperature'] == "38":
                text = text + ",请注意防暑降温"
            elif now_data['temperature'] == "39":
                text = text + ",请注意防暑降温"
            elif now_data['temperature'] == "29":
                text = text + ",请注意防暑降温"
            elif now_data['temperature'] == "28":
                text = text + ",请注意防暑降温"
            print(text)
            shengcheng_voice(text, './tianqi_voice/output.mp3', "./tianqi_voice/highoutput.mp3")  # 生成语音文件
            vs1053.send_voice_file_to_banduan("./tianqi_voice/highoutput.mp3", destination)  # 把生成的语音文件丢到板端去运行
    else:
        print("带音频的板端断开了连接 in get_tianqi")


def weather_forcast(destination):
    """
获取未来三天的天气信息
    """
    if destination in global_variable.users:
        # 创建一个tcp/ip协议的套接字
        clientSocket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        # 创建一个udp/ip的套接字
        host = 'api.seniverse.com'
        port = 80
        buffer_size = 1024
        address = (host, port)
        # 开始连接服务器地址
        clientSocket.connect(address)

        rul = "GET https://api.seniverse.com/v3/weather/daily.json?key=SXDxO4MIONcPLJWH7&location=ip&language=zh-Hans&unit=c\r\n\r\n"
        if clientSocket is None:
            print("无法连接当前的服务器！")
        else:
            print("已经连接服务器---> oK")
            clientSocket.send(rul.encode())
            time.sleep(0)
            # 接收服务器发送的数据
            data = clientSocket.recv(buffer_size)
            # 打印接收的数据
            print("接收服务器的数据为：{0}".format(str(data, encoding="utf8")))
            data = data.decode()
            data = json.loads(data)
            print(data)

            # 提取 "daily" 字段的值
            now_data1 = data['results'][0]['daily'][0]
            print(now_data1)
            print(now_data1['text_day'])
            # text = "今天白天" + now_data1['text_day'] + ",最高温度为" + now_data1['high'] + ",最低温度为" + now_data1['low']

            now_data2 = data['results'][0]['daily'][1]
            print(now_data2)
            text = "明天天气为" + now_data2['text_day'] + ",最高温度为" + now_data2['high'] + "摄氏度" + ",最低温度为" + now_data2[
                'low'] + "摄氏度"
            now_data3 = data['results'][0]['daily'][2]
            print(now_data3)
            text = text + ",后天天气为" + now_data3['text_day'] + ",最高温度为" + now_data3['high'] + "摄氏度" + ",最低温度为" + \
                   now_data3['low'] + "摄氏度"
            print(text)

            shengcheng_voice(text, './tianqi_voice/output.mp3', "./tianqi_voice/highoutput.mp3")  # 生成语音文件
            vs1053.send_voice_file_to_banduan("./tianqi_voice/highoutput.mp3", destination)  # 把生成的语音文件丢到板端去运行
    else:
        print("带音频的板端断开了连接 in weather_forcast")



def weather_jianche(destination):
    """
接入预警提示网站，当有天气预警信息发生的时候将发出提示
    :param destination:
    """
    if destination in global_variable.users:
        # 创建一个tcp/ip协议的套接字
        clientSocket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        # 创建一个udp/ip的套接字
        host = 'api.seniverse.com'
        port = 80
        buffer_size = 1024
        address = (host, port)
        # 开始连接服务器地址
        clientSocket.connect(address)

        # rul = "GET https://api.seniverse.com/v3/weather/daily.json?key=SXDxO4MIONcPLJWH7&location=ip&language=zh-Hans&unit=c\r\n\r\n"
        rul = "GET https://api.seniverse.com/v3/weather/alarm.json?key=ScuP2HT7qk1OO0Mg0&location=ip&detail=more\r\n\r\n"
        if clientSocket is None:
            print("无法连接当前的服务器！")
        else:
            print("已经连接服务器---> oK")
            clientSocket.send(rul.encode())
            time.sleep(0)
            # 接收服务器发送的数据
            data = clientSocket.recv(buffer_size)
            # 打印接收的数据
            # print("接收服务器的数据为：{0}".format(str(data, encoding="utf8")))
            data = data.decode()
            data = json.loads(data)
            print(data)
            # 提取 "daily" 字段的值
            now_data1 = data['results'][0]['alarms']
            print(now_data1)
            if len(now_data1) == 0:
                print("没有天气预警信息")
            else:
                temp = now_data1[0]
                text = temp['description']  # 这是详细的天气预警提示信息
                if text != global_variable.tianqi_text:  # 保证相同的预警信息只提醒啊一次
                    print("tetett#######")
                    global_variable.tianqi_text = text
                    shengcheng_voice(text, './tianqi_voice/output.mp3', "./tianqi_voice/highoutput.mp3")  # 生成语音文件
                    vs1053.send_voice_file_to_banduan("./tianqi_voice/highoutput.mp3", destination)  # 把生成的语音文件丢到板端去运行
    else:
        print("带音频的板端断开了连接 in weather_jianche")

def test(destination):
    if destination in global_variable.users:
        text = "广州市气象台17日18时14分发布雷雨大风黄色预警信号:受台风“泰利”外围螺旋雨带影响，预计未来2小时广州市越秀区、天河区有中到强雷雨，并伴有8级以上阵风和雷电，累积雨量20-40毫米。从17日18时14分起，广州市越秀区、天河区雷雨大风黄色预警信号生效，后续升级预警信号的可能性较小，请注意做好防御工作。广州市气象台07月17日18时14分发布"
        print(text)
        shengcheng_voice(text, './tianqi_voice/output.mp3', "./tianqi_voice/highoutput.mp3")  # 生成语音文件
        vs1053.send_voice_file_to_banduan("./tianqi_voice/highoutput.mp3", destination)  # 把生成的语音文件丢到板端去运行
    else:
        print("带音频的板端断开了连接 in weather_jianche")


def weather_jianche_zidingyi(destination):
    """
实现天气的检测，需要不断去检测天气的情况，但达到某设定的天气恶劣天气时主动发送进行天气播报
    :param destination:
    """
    if destination in global_variable.users:
        # 创建一个tcp/ip协议的套接字
        clientSocket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        # 创建一个udp/ip的套接字
        host = 'api.seniverse.com'
        port = 80
        buffer_size = 1024
        address = (host, port)
        # 开始连接服务器地址
        clientSocket.connect(address)

        rul = "GET https://api.seniverse.com/v3/weather/daily.json?key=SXDxO4MIONcPLJWH7&location=ip&language=zh-Hans&unit=c\r\n\r\n"
        if clientSocket is None:
            print("无法连接当前的服务器！")
        else:
            print("已经连接服务器---> oK")
            clientSocket.send(rul.encode())
            time.sleep(0)
            # 接收服务器发送的数据
            data = clientSocket.recv(buffer_size)
            # 打印接收的数据
            print("接收服务器的数据为：{0}".format(str(data, encoding="utf8")))
            data = data.decode()
            data = json.loads(data)
            print(data)
            # 天气现象等级强：沙尘暴>>沙尘暴>>扬沙>>浮尘>>暴雪/暴雨>>雷阵雨伴有冰雹>>大雪/大雨>>中雪/中雨>>雷阵雨>>小雪/小雨>>阵雪/阵雨/雨夹雪>>阴>>多云>>大部多云>>晴间多云>>晴
            # 提取 "daily" 字段的值
            now_data1 = data['results'][0]['daily'][0]
            print(now_data1)
            print(now_data1['text_day'])
            # text = "今天白天" + now_data1['text_day'] + ",最高温度为" + now_data1['high'] + ",最低温度为" + now_data1['low']

            now_data2 = data['results'][0]['daily'][1]
            print(now_data2)
            text = "明天天气为" + now_data2['text_day'] + ",最高温度为" + now_data2['high'] + "摄氏度" + ",最低温度为" + now_data2[
                'low'] + "摄氏度"
            now_data3 = data['results'][0]['daily'][2]
            print(now_data3)
            text = text + ",后天天气为" + now_data3['text_day'] + ",最高温度为" + now_data3['high'] + "摄氏度" + ",最低温度为" + \
                   now_data3['low'] + "摄氏度"
            print(text)
            shengcheng_voice(text, './tianqi_voice/output.mp3', "./tianqi_voice/highoutput.mp3")  # 生成语音文件
            vs1053.send_voice_file_to_banduan("./tianqi_voice/highoutput.mp3", destination)  # 把生成的语音文件丢到板端去运行
    else:
        print("带音频的板端断开了连接 in weather_jianche_zidingyi")






