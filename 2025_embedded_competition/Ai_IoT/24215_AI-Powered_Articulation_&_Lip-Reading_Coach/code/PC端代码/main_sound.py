import subprocess
import sys

# 运行音频接收程序
audio_proc = subprocess.Popen([sys.executable, "data_receive_audio.py"])
print("音频接收程序已启动。")

# 等待用户输入命令
while True:
    cmd = input("请输入命令（输入1发送回车到HiTool）：").strip()
    if cmd == "1":
        # 调用 send_to_HiTool.py
        subprocess.run([sys.executable, "send_to_HiTool.py"])
        print("已向HiTool发送回车。")
    else:
        print("未知命令，请重新输入。")