from urllib.parse import unquote
import urllib.parse
import json
import global_variable
import time
import gettianqi
import vs1053
import select
import max30102


def yao_reciive_shezhi_url_decode(data):
    """
对接收到的URL数据进行解码并存放，解码后类似的数据格式为：
{"name":"感冒灵","dosage":"1片","box":"1","quantity":"100","date":"2025-12-15","indication":"感冒","remark":"无"}
    :param data: 未解码前的URL数据
    """
    print(data)
    decoded_data = unquote(data)
    print(data)
    data_dict = json.loads(decoded_data)
    print(data_dict)
    print(data_dict['name'])
    print(data_dict['dosage'])
    print(data_dict['box'])
    print(data_dict['quantity'])
    #  存放或更新药品库存等数据
    index = int(data_dict['box'])
    global_variable.medicine[index]['box'] = int(data_dict['box'])
    global_variable.medicine[index]['name'] = data_dict['name']
    global_variable.medicine[index]['quantity'] = int(data_dict['quantity'])
    # global_variable.medicine[index]['dosage'] = data_dict['dosage']
    print("药品存量：", global_variable.medicine)
    # yao_kucun_sendto_xiaochengxu()


def yao_kucun_sendto_xiaochengxu(destination):
    """
发送药品的库存信息到小程序上显示
    """
    for item in global_variable.medicine:
        if item:  # 检查字典是否为空
            medicine_kucen = {key: value for key, value in item.items() if key != 'dosage'}
            medicine_kucen = str(medicine_kucen)
            medicine_kucen_encode = urllib.parse.quote(medicine_kucen)
            print(item)
            print(medicine_kucen)
            print(medicine_kucen_encode)
            global_variable.users[destination].send("medicine".encode())
            time.sleep(0.1)
            global_variable.users[destination].send(medicine_kucen_encode.encode())
            time.sleep(0.1)
        time.sleep(0.1)
    global_variable.users[destination].send("end".encode())



def yao_receive_dinshi_time(data):
    """
接收到的数据解码后的格式为
{"selectedData":[{"title":"止痛药","value":"5"}],"reminderTime1":"02:07","reminderTime2":"","reminderTime3":""}
进行一定的处理后将数据存放到全局变量列表global_variable.medicine_time_and_message里面
    :param data：未进行URL解码前的数据
    """
    print("test in yao_receive_dinshi_time")
    decoded_data = unquote(data)
    data_dict = json.loads(decoded_data)
    print(data_dict)
    print(data_dict['selectedData'])
    # medicine_dinshi_list = data_dict['selectedData']  # 提取出键为selectedData的列表数据
    # print(medicine_dinshi_list)
    print("medicine kecun message:", global_variable.medicine)
    if data_dict['reminderTime1']:
        print("dinshi time1:", data_dict['reminderTime1'])
        for item in data_dict['selectedData']:  # 轮询列表里面的字典元素，每个字典元素代码着一种用药提醒
            if item:
                for medicine in global_variable.medicine:  # 注意这个medicine是库存列表global_variable.medicine里面的元素，即是一个字典
                    if medicine:
                        if medicine['name'] == item['title']:  # 如果找到药品所放的药箱号，
                            print("cha dao box:", medicine['box'])
                            if data_dict['reminderTime1'] in global_variable.medicine_time_and_message:
                                if medicine['box'] not in global_variable.medicine_time_and_message[data_dict['reminderTime1']]:
                                    global_variable.medicine_time_and_message[data_dict['reminderTime1']].append(medicine['box'])
                                    global_variable.medicine_time_and_message[data_dict['reminderTime1']] = sorted( global_variable.medicine_time_and_message[data_dict['reminderTime1']])  # 排序
                            else:
                                global_variable.medicine_time_and_message[data_dict['reminderTime1']] = [medicine['box']]
                            global_variable.medicine[medicine['box']]['dosage'] = int(item['value'])
                            print("medicine kecun message11:", global_variable.medicine)
        print("time message:", global_variable.medicine_time_and_message)
    if data_dict['reminderTime2']:
        print("dinshi time2:", data_dict['reminderTime2'])
        for item in data_dict['selectedData']:  # 轮询列表里面的字典元素，每个字典元素代码着一种用药提醒
            if item:
                for medicine in global_variable.medicine:  # 注意这个medicine是库存列表global_variable.medicine里面的元素，即是一个字典
                    if medicine:
                        if medicine['name'] == item['title']:  # 如果找到药品所放的药箱号，
                            print("cha dao box:", medicine['box'])
                            if data_dict['reminderTime2'] in global_variable.medicine_time_and_message:
                                if medicine['box'] not in global_variable.medicine_time_and_message[data_dict['reminderTime2']]:
                                    global_variable.medicine_time_and_message[data_dict['reminderTime2']].append(medicine['box'])
                                    global_variable.medicine_time_and_message[data_dict['reminderTime2']] = sorted(global_variable.medicine_time_and_message[data_dict['reminderTime2']])  # 排序
                            else:
                                global_variable.medicine_time_and_message[data_dict['reminderTime2']] = [medicine['box']]
                            global_variable.medicine[medicine['box']]['dosage'] = int(item['value'])
                            print("medicine kecun message11:", global_variable.medicine)
        print("time message:", global_variable.medicine_time_and_message)
    if data_dict['reminderTime3']:
        print("dinshi time3:", data_dict['reminderTime3'])
        for item in data_dict['selectedData']:  # 轮询列表里面的字典元素，每个字典元素代码着一种用药提醒
            if item:
                for medicine in global_variable.medicine:  # 注意这个medicine是库存列表global_variable.medicine里面的元素，即是一个字典
                    if medicine:
                        if medicine['name'] == item['title']:  # 如果找到药品所放的药箱号，
                            print("cha dao box:", medicine['box'])
                            if data_dict['reminderTime3'] in global_variable.medicine_time_and_message:
                                if medicine['box'] not in global_variable.medicine_time_and_message[data_dict['reminderTime3']]:
                                    global_variable.medicine_time_and_message[data_dict['reminderTime3']].append(medicine['box'])
                                    global_variable.medicine_time_and_message[data_dict['reminderTime3']] = sorted(global_variable.medicine_time_and_message[data_dict['reminderTime3']])  # 排序
                            else:
                                global_variable.medicine_time_and_message[data_dict['reminderTime3']] = [medicine['box']]
                            global_variable.medicine[medicine['box']]['dosage'] = int(item['value'])
                            print("medicine kecun message11:", global_variable.medicine)
        print("time message:", global_variable.medicine_time_and_message)


def yao_contronl_banduan(destination, target):
    """
发送舵机需要转动到的目标位置的信息
    :param target: 需要转动的目标药箱号
    :param destination: 板端的用户名
    """
    if destination in global_variable.users:  # 如果用户process1已经在连接了
        print("test in yao_contronl_banduan")
        contronl_count = "control:" + str(target - global_variable.banduan_weizhi)
        print("板端需要转动的次数", contronl_count)
        global_variable.users[str(destination)].send(str(contronl_count).encode())  # 发送控制数据到板端
        print("此时板子的位置：", global_variable.banduan_weizhi)
        global_variable.banduan_weizhi = target
        print("转动后板子的位置：", global_variable.banduan_weizhi)
    else:
        print("process1 没有连接 in yao_contronl_banduan")


def yao_banduan_weizhi_reset(destination):
    """
取药完成后板端药箱复位到一号药箱位置
    :param destination:板端的用户名
    """
    if destination in global_variable.users:  # 如果用户process1已经在连接了
        if global_variable.banduan_weizhi == 1:
            reset_data = "reset:" + str(0)
        else:
            reset_data = "reset:" + str(7 - global_variable.banduan_weizhi)
        global_variable.users[str(destination)].send(str(reset_data).encode())  # 发送控制数据到板端
        text = "取药已完成，请尽快用药"
        gettianqi.shengcheng_voice(text, './temp_voice/output.mp3', "./temp_voice/highoutput.mp3")
        vs1053.send_voice_file_to_banduan("./temp_voice/highoutput.mp3", destination)  # 发送音频文件到板端的接口函数
    else:
        print("process1 没有连接 in yao_banduan_weizhi_reset")



def yao_remind_banduan(destination):
    """
检测时间是否到设定时间，并发送用药提醒语音到板端
    :param destination: 板端的用户名
    """
    if destination in global_variable.users:  # 如果用户process1已经在连接了
        print("test in yao_remind_banduan")
        if global_variable.current_time in global_variable.medicine_time_and_message:
            time_jilu = global_variable.current_time  # 记录时间，防止丢失
            print("remind before:", global_variable.medicine_time_and_message)
            # 检测等会后几种药要取
            list_len = len(global_variable.medicine_time_and_message[str(time_jilu)])
            data1 = 0
            if list_len > 0:
                text = "您的吃药时间到了，等会需要取" + str(list_len) + "种药品，您可以先测量血氧心率情况，测量完成后可以使用控制指令进入取药环节"
                print(text)
                gettianqi.shengcheng_voice(text, './temp_voice/output.mp3', "./temp_voice/highoutput.mp3")
                vs1053.send_voice_file_to_banduan("./temp_voice/highoutput.mp3", destination)  # 发送音频文件到板端的接口函数
                while True:  # 循环播放用药提醒语音,等待开始取药命令
                    # vs1053.send_voice_file_to_banduan("./temp_voice/highoutput.mp3", destination)  # 发送音频文件到板端的接口函数
                    readable1, writable1, errored1 = select.select(global_variable.client_sockets, [], [], 0)  #这个监听端口后面考虑下是否需要改动
                    for sock in readable1:
                        data1 = sock.recv(1024)
                        print(data1)
                        if data1.startswith(b"Heart"):  # 接收到板端的血氧数据后进行一定的处理及时把所有的血氧数据发送到小程序中
                            max30102.receive_banduan(data1, 'app')  # 后面这个参数需要换成小程序的用户别名
                    if data1 == b'qu yao':  # 后面考虑下是否收到数据就行
                        break

            # 开始发送发送这个逐药品提醒数据到板端提醒
            for element in global_variable.medicine_time_and_message[str(time_jilu)]:
                print("目前检索到的药箱号为：", element)
                text = "您需要取" + str(global_variable.medicine[element]["name"]) + str(global_variable.medicine[element]["dosage"]) + "个分量" + "，请注意不要取错，取完请说控制指令进入下一个"
                print(text)
                gettianqi.shengcheng_voice(text, './temp_voice/output.mp3', "./temp_voice/highoutput.mp3")
                yao_contronl_banduan(destination, element)  # 发送药箱的转动信息到板端，重要
                vs1053.send_voice_file_to_banduan("./temp_voice/highoutput.mp3", destination)  # 发送音频文件到板端的接口函数
                data1 = 0
                while True:  # 循环播放用药提醒语音，这个后面考虑下是否需要循环播放
                    # vs1053.send_voice_file_to_banduan("./temp_voice/highoutput.mp3", destination)  # 发送音频文件到板端的接口函数
                    readable1, writable1, errored1 = select.select(global_variable.client_sockets, [], [], 0)  #这个监听端口后面考虑下是否需要改动
                    for sock in readable1:
                        data1 = sock.recv(1024)
                        print(data1)
                    if data1 == b'next yao':
                        print("取药前：", global_variable.medicine)
                        global_variable.medicine[element]['quantity'] = global_variable.medicine[element]['quantity'] - global_variable.medicine[element]['dosage']
                        print("取药后：", global_variable.medicine)
                        break
            yao_banduan_weizhi_reset(destination)  # 复位药箱到一号药箱
            # 提醒过后把定时信息清零
            del global_variable.medicine_time_and_message[str(time_jilu)]
            print("remind after:", global_variable.medicine_time_and_message)
        if global_variable.current_time == global_variable.max30102_time:   # 检测是否到测量血氧的时间
            if global_variable.max30102_time_flag == 0:
                text = "测量血氧心率的时间到了，为了您的身心健康，请您按时测量"
                print(text)
                gettianqi.shengcheng_voice(text, './temp_voice/output.mp3', "./temp_voice/highoutput.mp3")
                vs1053.send_voice_file_to_banduan("./temp_voice/highoutput.mp3", destination)  # 发送音频文件到板端的接口函数
                data1 = 0
                while True:  # 循环播放用药提醒语音,等待开始取药命令
                    readable1, writable1, errored1 = select.select(global_variable.client_sockets, [], [],0)  # 这个监听端口后面考虑下是否需要改动
                    for sock in readable1:
                        data2 = sock.recv(1024)
                        print(data2)
                        if data2.startswith(b"Heart"):  # 接收到板端的血氧数据后进行一定的处理及时把所有的血氧数据发送到小程序中
                            max30102.receive_banduan(data2, 'app')  # 后面这个参数需要换成小程序的用户别名
                            data1 = 1
                            break
                    if data1 == 1:
                        break
                text = "已完成测量，孝心小助手先退下了"
                print(text)
                gettianqi.shengcheng_voice(text, './temp_voice/output.mp3', "./temp_voice/highoutput.mp3")
                vs1053.send_voice_file_to_banduan("./temp_voice/highoutput.mp3", destination)  # 发送音频文件到板端的接口函数
                global_variable.max30102_time_flag = 1
        else:
            global_variable.max30102_time_flag = 0  # 保证了不会重复测量
    else:
        print("process1 没有连接 in yao_remind_banduan")
    if "process2" not in global_variable.users:  # 如果用户process1已经在连接了
        print("process2 没有连接 in yao_remind_banduan")



