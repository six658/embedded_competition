import pyautogui
import time

# 获取当前鼠标的坐标
while True:
    x, y = pyautogui.position()

    print(f"鼠标坐标：{x}, {y}")
