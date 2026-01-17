import os
import tkinter as tk
from app_controller import AppController
from tkinter import ttk

def   main():
    # 启动前清空指定目录下所有文件
    import glob, shutil
    clear_dirs = [
        r"E:\auto_output",
        r"E:\system\desktop\qiansai\resource\audio",
        r"E:\system\desktop\qiansai\resource\audio_input",
        r"E:\system\desktop\qiansai\resource\audio_output",
        r"E:\system\desktop\qiansai\resource\video",
        r"E:\system\desktop\qiansai\resource\video_final",
        r"E:\system\desktop\qiansai\resource\video_lip",
    ]
    import stat
    for d in clear_dirs:
        for f in glob.glob(d + r"/*"):
            try:
                if os.path.isfile(f) or os.path.islink(f):
                    try:
                        os.chmod(f, stat.S_IWRITE)
                    except Exception:
                        pass
                    os.unlink(f)
                elif os.path.isdir(f):
                    shutil.rmtree(f)
            except Exception as e:
                print(f"[清理警告] 无法删除 {f}: {e}")
    root = tk.Tk()
    screen_width = root.winfo_screenwidth()
    screen_height = root.winfo_screenheight()
    root.configure(bg='white')
    # 设置主窗口的大小与屏幕一致
    root.geometry(f'{int(0.9*screen_width)}x{int(0.9*screen_height)}')
    root.title("国际化聋人发音唇语矫正系统")

    app_controller = AppController(root)
    root.mainloop()

if __name__ == "__main__":
    main()