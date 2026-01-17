import win32gui
import win32con
import win32api
import time

def find_window(window_title_contains):
    def callback(hwnd, hwnds):
        if window_title_contains.lower() in win32gui.GetWindowText(hwnd).lower():
            hwnds.append(hwnd)
        return True
    hwnds = []
    win32gui.EnumWindows(callback, hwnds)
    return hwnds[0] if hwnds else None

def focus_window(hwnd):
    win32gui.ShowWindow(hwnd, win32con.SW_RESTORE)
    win32gui.SetForegroundWindow(hwnd)
    time.sleep(0.3)  # 给一点时间让窗口获得焦点

def press_enter(times=1):
    for _ in range(times):
        win32api.keybd_event(win32con.VK_RETURN, 0, 0, 0)
        time.sleep(0.05)
        win32api.keybd_event(win32con.VK_RETURN, 0, win32con.KEYEVENTF_KEYUP, 0)
        time.sleep(0.2)

if __name__ == "__main__":
    hwnd = find_window("HiTool-Hi3516DV300")
    if not hwnd:
        print("未找到目标窗口，请确认 HiTool 是否已启动。")
        exit()

    # 保存当前前台窗口
    prev_hwnd = win32gui.GetForegroundWindow()
    try:
        focus_window(hwnd)
        print("正在发送两个回车...")
        press_enter(2)

    finally:
        focus_window(prev_hwnd)
        print("已恢复原窗口焦点。")