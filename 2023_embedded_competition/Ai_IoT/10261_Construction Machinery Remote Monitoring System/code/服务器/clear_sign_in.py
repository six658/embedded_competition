# -*- coding: utf-8 -*-
# 凌晨三点清理打卡记录
import os
import shutil
import schedule
import time

def clear_sign_in_folder():
    # 指定Sign_in文件夹路径
    folder_path = "./Sign_in"

    # 检查Sign_in文件夹是否存在
    if os.path.exists(folder_path):
        # 获取Sign_in文件夹下的所有文件
        file_list = os.listdir(folder_path)

        # 遍历文件列表，删除文件
        for file_name in file_list:
            file_path = os.path.join(folder_path, file_name)
            os.remove(file_path)

        print("clear ok")
    else:
        print("no file")

# 定义定时任务
schedule.every().day.at("03:00").do(clear_sign_in_folder)

while True:
    # 运行待执行的定时任务
    schedule.run_pending()
    time.sleep(1)