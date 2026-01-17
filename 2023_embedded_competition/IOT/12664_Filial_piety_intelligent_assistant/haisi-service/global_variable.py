import os
import datetime

# 创建空的客户端socket列表
client_sockets = []
users = {}
PASSWORD = "12345"

# 天气预警信息的获取
tianqi_text = ""

# 实时时间
current_time = 0  # 存放当前的实时时间，只有时和分
# 药箱的实时位置
banduan_weizhi = 1
# 药箱需要转动到的目标位置
banduan_target_weizhi = 1

# 设置血氧测量的定时时间
max30102_time = 0
max30102_time_flag = 0 #为0表示未提醒，为1表示已提醒

# 设置药箱存药的相关情况
# medicine = [{}, {"box": 1, "name": "止痛药", "quantity": 100, "dosage": 3}, {}, {}, {"box": 4, "name": "感冒药", "quantity": 80, "dosage": 5},  {}, {}]  # 从下标为1的开始，表示一号药箱，里面的字典数据存放的是药品的相关信息
medicine = [{}, {}, {}, {}, {}, {}, {}]
#  设置药箱取药的提醒数据情况，提醒时间，需要提醒的药品等
# medicine_time_and_message = {'14:39': [1, 4]}
medicine_time_and_message = {}

# 文字转语音引擎初始化
engine = 0

# 小程序发送的音频文件的数量为（xiaoxu_file_count-1）
xiaoxu_file_count = 1
# 小程序最新发送到板端的音频文件的后缀名，即之前最新发送到小程序的音频文件为banduan{banduan_to_xiaochengxu_file_count}.wav
xiaoxu_to_banduan_file_count = 0


# 板端发送的音频文件的数据为（banduan_file_count-1）
banduan_file_count = 1
# 板端中发送上来的音频文件已经发往小程序的文件最新后缀名,即之前最新发送到小程序的音频文件为banduan{banduan_to_xiaochengxu_file_count}.wav
banduan_to_xiaochengxu_file_count = 0

# 音乐文件的音频文件的数量
music_file_count = 1

# 定义获取文件修改日期函数
def get_file_time(file_path):
    """
获取文件的修改如期并将其返回
    :param file_path: 修改操作的文件（包含路径）
    :return: 文件的修改日期
    """
    # 文件路径
    # file_path = 'output.mp3'
    # 获取文件修改时间戳
    timestamp = os.path.getmtime(file_path)
    # 将时间戳转换为可读日期时间
    modified_date = datetime.datetime.fromtimestamp(timestamp)
    # 格式化日期时间
    formatted_date = modified_date.strftime("%Y-%m-%d %H:%M")
    # 打印格式化后的日期时间
    print('文件修改日期:', formatted_date)
    return formatted_date


# 接收小程序发送过来的歌曲名称并下载
import requests
def search_and_download_music(song_name, limit):
    """
接收小程序发送过来的歌曲名称，并下载到指定的目录中
    :param song_name: 歌曲名称
    :param limit: 一般为1
    """
    url = f"https://music.163.com/api/search/get?s={song_name}&type=1&limit={limit}"
    response = requests.get(url)
    results = response.json()
    if 'result' in results and 'songs' in results['result']:
        songs = results['result']['songs']
        if len(songs) > 0:
            song = songs[0]
            song_id = song['id']
            file_name = "./music/" + song_name + ".mp3"
            url = f"https://music.163.com/song/media/outer/url?id={song_id}.mp3"
            response = requests.get(url)
            with open(file_name, 'wb') as f:
                f.write(response.content)
            print(f'Successfully downloaded {file_name}!')
        else:
            print('No search results found.')
    else:
        print('No search results found.')