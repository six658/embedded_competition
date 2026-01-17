import customtkinter as ctk
import tkinter.messagebox as messagebox
import tkinter.filedialog as filedialog
import threading
import keyboard
import subprocess
import os
import time
import tkinter as tk
import webbrowser

ctk.set_appearance_mode("dark")
ctk.set_default_color_theme("blue")

# ====== 新增: 科技感蓝色美化 ======
PRIMARY_DARK = '#0A192F'      # 深蓝
ACCENT_BLUE = '#64FFDA'       # 高亮蓝
WHITE = '#FFFFFF'
GRAY = '#222B3A'
LIGHT_GRAY = '#2C3E50'
SELECT_BG = '#112240'
SELECT_FG = ACCENT_BLUE
FONT_MAIN = ('Segoe UI', 10)
FONT_TITLE = ('Segoe UI', 12, 'bold')
FONT_LABEL = ('Segoe UI', 10)

COMMON_KEYS = [
    # 字母
    *[chr(i) for i in range(ord('a'), ord('z')+1)],
    # 数字
    *[str(i) for i in range(0, 10)],
    # 功能键
    'esc', 'tab', 'caps_lock', 'shift', 'ctrl', 'alt', 'space', 'enter', 'backspace',
    'insert', 'delete', 'home', 'end', 'page_up', 'page_down',
    'left', 'right', 'up', 'down',
    *[f'f{i}' for i in range(1, 13)],
    # 常用符号
    '-', '=', '[', ']', ';', "'", ',', '.', '/', '\\', '`',
    # 额外功能键
    'print_screen', 'scroll_lock', 'pause', 'menu', 'num_lock',
    'windows', 'left windows', 'right windows',
    'media_play_pause', 'media_next', 'media_previous', 'media_stop',
    'volume_up', 'volume_down', 'volume_mute',
]

OPERATION_TYPES = ["运行程序", "打开文件", "发送快捷键", "发送文本", "打开网页"]

class KeyMapperApp(ctk.CTk):
    def __init__(self):
        super().__init__()
        self.title("🦾 启旋星键Lite 自定义终端")
        self.geometry("900x500")  # 初始大小
        self.minsize(600, 350)
        self.resizable(True, True)
        self.mappings = []
        self.simple_mappings = {}

        # 字体对象
        self.font_main = ctk.CTkFont(family="Segoe UI", size=14)
        self.font_title = ctk.CTkFont(family="Segoe UI", size=18, weight="bold")

        # 绑定窗口大小变化
        self.bind("<Configure>", self.on_resize)

        # 主布局：左右分栏
        self.grid_columnconfigure(0, weight=1, uniform="a")
        self.grid_columnconfigure(1, weight=1, uniform="a")
        self.grid_rowconfigure(0, weight=1)

        # 左侧卡片：添加映射
        left_card = ctk.CTkFrame(self, corner_radius=16)
        left_card.grid(row=0, column=0, padx=24, pady=24, sticky="nsew")
        for i in range(10):
            left_card.grid_rowconfigure(i, weight=1)
        left_card.grid_columnconfigure(0, weight=1)
        left_card.grid_columnconfigure(1, weight=1)
        left_card.grid_columnconfigure(2, weight=1)
        ctk.CTkLabel(left_card, text="单键→单键映射", font=self.font_title).grid(row=0, column=0, columnspan=3, pady=(8,0))
        ctk.CTkLabel(left_card, text="原始键").grid(row=1, column=0, sticky="e")
        self.src_key_var = ctk.StringVar()
        self.src_key_entry = ctk.CTkEntry(left_card, textvariable=self.src_key_var, font=self.font_main)
        self.src_key_entry.grid(row=1, column=1, padx=4)
        self.src_key_entry.bind("<Button-1>", lambda e: self.open_key_selector(self.src_key_var, self.src_key_entry))
        ctk.CTkLabel(left_card, text="目标键").grid(row=2, column=0, sticky="e")
        self.dst_key_var = ctk.StringVar()
        self.dst_key_entry = ctk.CTkEntry(left_card, textvariable=self.dst_key_var, font=self.font_main)
        self.dst_key_entry.grid(row=2, column=1, padx=4)
        self.dst_key_entry.bind("<Button-1>", lambda e: self.open_key_selector(self.dst_key_var, self.dst_key_entry))
        ctk.CTkButton(left_card, text="添加单键映射", command=self.add_simple_mapping).grid(row=3, column=0, columnspan=3, pady=4)
        self.simple_mapping_list = ctk.CTkTextbox(left_card, width=220, height=60, font=("Consolas", 11), state="disabled")
        self.simple_mapping_list.grid(row=4, column=0, columnspan=3, pady=4)
        ctk.CTkLabel(left_card, text="组合键→操作", font=self.font_title).grid(row=5, column=0, columnspan=3, pady=(16,0))
        ctk.CTkLabel(left_card, text="原始快捷键").grid(row=6, column=0, sticky="e")
        self.hotkey_entry = ctk.CTkEntry(left_card, width=120, font=("Consolas", 11), corner_radius=8, border_width=2, border_color="#64FFDA", fg_color="#222B3A", text_color="#64FFDA", placeholder_text="如 ctrl+alt+p")
        self.hotkey_entry.grid(row=6, column=1, padx=4)
        ctk.CTkLabel(left_card, text="操作类型").grid(row=7, column=0, sticky="e")
        self.op_type = ctk.CTkComboBox(left_card, width=120, values=OPERATION_TYPES, state="readonly", command=self.on_op_type_change)
        self.op_type.grid(row=7, column=1, padx=4)
        # 先创建所有相关控件
        self.param_label = ctk.CTkLabel(left_card, text="程序/文件路径：", font=("Segoe UI", 12), text_color="#64FFDA")
        self.param_entry = ctk.CTkEntry(left_card, width=180, font=("Consolas", 11), corner_radius=8, border_width=2, border_color="#64FFDA", fg_color="#222B3A", text_color="#64FFDA", placeholder_text="请选择或输入路径")
        self.choose_btn = ctk.CTkButton(left_card, text="选择...", width=60, command=self.choose_file, fg_color="#1976D2", hover_color="#64FFDA", text_color="#fff", font=("Segoe UI", 11, "bold"))
        self.text_label = ctk.CTkLabel(left_card, text="发送文本内容：", font=("Segoe UI", 12), text_color="#64FFDA")
        self.text_entry = ctk.CTkEntry(left_card, width=180, font=("Consolas", 11), corner_radius=8, border_width=2, border_color="#64FFDA", fg_color="#222B3A", text_color="#64FFDA", placeholder_text="请输入要发送的文本")
        self.target_key_label = ctk.CTkLabel(left_card, text="目标快捷键：", font=("Segoe UI", 12), text_color="#64FFDA")
        self.target_key_entry = ctk.CTkEntry(left_card, width=120, font=("Consolas", 11), corner_radius=8, border_width=2, border_color="#64FFDA", fg_color="#222B3A", text_color="#64FFDA", placeholder_text="请输入目标快捷键")
        self.add_btn = ctk.CTkButton(left_card, text="添加组合键映射", command=self.add_mapping)
        self.add_btn.grid(row=9, column=0, columnspan=3, pady=8)

        # 右侧卡片：映射列表
        right_card = ctk.CTkFrame(self, corner_radius=16)
        right_card.grid(row=0, column=1, padx=24, pady=24, sticky="nsew")
        right_card.grid_rowconfigure(0, weight=0)
        right_card.grid_rowconfigure(1, weight=0)
        right_card.grid_rowconfigure(2, weight=0)
        right_card.grid_rowconfigure(3, weight=1)
        right_card.grid_columnconfigure(0, weight=1)
        ctk.CTkLabel(right_card, text="所有映射", font=self.font_title).grid(row=0, column=0, pady=(8,0), sticky="ew")
        self.mapping_list = tk.Listbox(
            right_card,
            font=("Consolas", 11),
            height=10,
            selectmode=tk.SINGLE,
            bg=GRAY,
            fg=WHITE,
            selectbackground=SELECT_BG,
            selectforeground=ACCENT_BLUE,
            highlightthickness=0,
            bd=0,
            relief="flat"
        )
        self.mapping_list.grid(row=1, column=0, sticky="ew", padx=8, pady=8)
        ctk.CTkButton(right_card, text="删除选中映射", command=self.delete_selected).grid(row=2, column=0, pady=4)
        ctk.CTkLabel(right_card, text="按ESC退出程序。删除选中映射请用按钮。", font=("Segoe UI", 10)).grid(row=3, column=0, pady=4)

        print(f"初始化时 op_type: {self.op_type.get()}")
        # 创建完所有控件后再调用
        self.op_type.set(OPERATION_TYPES[0])
        self.on_op_type_change()
        self.listener_thread = threading.Thread(target=self.listen_keys, daemon=True)
        self.listener_thread.start()

    def on_resize(self, event):
        base_width = 900
        scale = max(1.0, min(event.width / base_width, 2.0))  # 最小1倍，最大2倍
        self.font_main.configure(size=int(14 * scale))
        self.font_title.configure(size=int(18 * scale))

    def on_op_type_change(self, event=None):
        op = self.op_type.get()
        print(f"op_type: {op}")
        # 隐藏所有参数相关控件
        self.param_label.grid_remove()
        self.param_entry.grid_remove()
        self.choose_btn.grid_remove()
        self.text_label.grid_remove()
        self.text_entry.grid_remove()
        self.target_key_label.grid_remove()
        self.target_key_entry.grid_remove()
        # 清空内容
        self.param_entry.delete(0, "end")
        self.text_entry.delete(0, "end")
        self.target_key_entry.delete(0, "end")
        # 根据操作类型显示对应控件和提示
        if "快捷键" in op:
            self.target_key_label.grid(row=8, column=0, sticky="e")
            self.target_key_entry.grid(row=8, column=1, padx=4)
        elif "文本" in op:
            self.text_label.grid(row=8, column=0, sticky="e")
            self.text_entry.grid(row=8, column=1, padx=4)
        elif "网页" in op:
            self.param_label.configure(text="网址：")
            self.param_label.grid(row=8, column=0, sticky="e")
            self.param_entry.grid(row=8, column=1, padx=4)
        else:
            self.param_label.configure(text="程序/文件路径：" if "程序" in op else "文件路径：")
            self.param_label.grid(row=8, column=0, sticky="e")
            self.param_entry.grid(row=8, column=1, padx=4)
            self.choose_btn.grid(row=8, column=2, padx=2)
        self.update()  # 强制刷新

    def choose_file(self):
        op = self.op_type.get()
        if op == "运行程序":
            path = filedialog.askopenfilename(title="选择程序", filetypes=[("可执行文件", "*.exe;*.bat;*.cmd;*.lnk"), ("所有文件", "*.*")])
        else:
            path = filedialog.askopenfilename(title="选择文件")
        if path:
            self.param_entry.delete(0, ctk.END)
            self.param_entry.insert(0, path)

    def open_key_selector(self, target_var, entry_widget):
        # 确保坐标刷新
        self.update_idletasks()
        entry_widget.update_idletasks()
        # 获取输入框在屏幕上的位置
        x = entry_widget.winfo_rootx()
        y = entry_widget.winfo_rooty() + entry_widget.winfo_height()
        # 创建弹窗
        win = ctk.CTkToplevel(self)
        win.title("选择键")
        win.overrideredirect(True)
        win.geometry(f"220x320+{x}+{y}")
        win.attributes("-topmost", True)
        # 用 tk.Frame + tk.Listbox + tk.Scrollbar 实现高亮和流畅点击
        frame = tk.Frame(win, bg="#222B3A", bd=0, highlightthickness=0)
        frame.pack(fill="both", expand=True, padx=2, pady=2)
        listbox = tk.Listbox(frame, width=20, height=14, font=("Consolas", 11), bg="#222B3A", fg="#64FFDA",
                             selectbackground="#112240", selectforeground="#64FFDA", relief="flat", activestyle="none", highlightthickness=0, bd=0)
        listbox.pack(side="left", fill="both", expand=True)
        scrollbar = tk.Scrollbar(frame, command=listbox.yview)
        scrollbar.pack(side="right", fill="y")
        listbox.config(yscrollcommand=scrollbar.set)
        for key in COMMON_KEYS:
            listbox.insert(tk.END, key)
        # 鼠标悬浮高亮
        def on_motion(event):
            idx = listbox.nearest(event.y)
            listbox.selection_clear(0, tk.END)
            listbox.selection_set(idx)
        listbox.bind("<Motion>", on_motion)
        # 点击选项
        def on_select(event=None):
            idxs = listbox.curselection()
            if idxs:
                value = listbox.get(idxs[0])
                target_var.set(value)
                fade_out(win)
        listbox.bind("<Button-1>", on_select)
        listbox.bind("<Return>", on_select)
        # 关闭弹窗动画
        def fade_out(window, alpha=1.0):
            if alpha > 0:
                window.attributes("-alpha", alpha)
                window.after(10, lambda: fade_out(window, alpha-0.08))
            else:
                window.destroy()
        # 失去焦点自动关闭
        def on_focus_out(event):
            fade_out(win)
        win.bind("<FocusOut>", on_focus_out)
        # 初始淡入
        def fade_in(window, alpha=0.0):
            if alpha < 1.0:
                window.attributes("-alpha", alpha)
                window.after(10, lambda: fade_in(window, alpha+0.08))
            else:
                window.attributes("-alpha", 1.0)
        win.attributes("-alpha", 0.0)
        fade_in(win)
        # 让弹窗获取焦点
        win.focus_force()
        listbox.focus_set()

    def add_simple_mapping(self):
        src = self.src_key_var.get().strip().lower()
        dst = self.dst_key_var.get().strip().lower()
        if not src or not dst:
            messagebox.showwarning("输入错误", "请输入原始键和目标键。")
            return
        if src == dst:
            messagebox.showwarning("输入错误", "原始键和目标键不能相同。")
            return
        if src in self.simple_mappings:
            messagebox.showwarning("重复映射", f"已经存在对 {src} 的映射。")
            return
        self.simple_mappings[src] = dst
        self.update_simple_mapping_list()
        self.update_mapping_list()
        self.src_key_var.set("")
        self.dst_key_var.set("")

    def update_simple_mapping_list(self):
        self.simple_mapping_list.configure(state="normal")
        self.simple_mapping_list.delete("1.0", "end")
        for src, dst in self.simple_mappings.items():
            self.simple_mapping_list.insert("end", f"{src} → {dst}\n")
        self.simple_mapping_list.configure(state="disabled")

    def add_mapping(self):
        hotkey = self.hotkey_entry.get().strip().lower()
        op_type = self.op_type.get()
        param = self.param_entry.get().strip() if op_type not in ["发送快捷键", "发送文本"] else ""
        target_key = self.target_key_entry.get().strip().lower() if op_type == "发送快捷键" else ""
        text = self.text_entry.get() if op_type == "发送文本" else ""
        if not hotkey:
            messagebox.showwarning("输入错误", "请输入原始快捷键。")
            return
        if op_type == "发送快捷键" and not target_key:
            messagebox.showwarning("输入错误", "请输入目标快捷键。")
            return
        if op_type == "发送文本" and not text:
            messagebox.showwarning("输入错误", "请输入要发送的文本。")
            return
        if op_type == "打开网页" and not param:
            messagebox.showwarning("输入错误", "请输入网址。")
            return
        if op_type not in ["发送快捷键", "发送文本", "打开网页"] and not param:
            messagebox.showwarning("输入错误", "请输入程序/文件路径。")
            return
        for m in self.mappings:
            if m['hotkey'] == hotkey and m['op_type'] == op_type and m['param'] == param and m['target_key'] == target_key and m.get('text',"") == text:
                messagebox.showwarning("重复映射", "该组合键映射已存在。")
                return
        self.mappings.append({
            'hotkey': hotkey,
            'op_type': op_type,
            'param': param,
            'target_key': target_key,
            'text': text,
            'handler': None
        })
        self.update_mapping_list()
        self.hotkey_entry.delete(0, "end")
        self.param_entry.delete(0, "end")
        self.target_key_entry.delete(0, "end")
        self.text_entry.delete(0, "end")

    def update_mapping_list(self):
        self.mapping_list.delete(0, tk.END)
        # 先显示单键映射
        for src, dst in self.simple_mappings.items():
            self.mapping_list.insert(tk.END, f"{src} → {dst}（单键映射）")
        # 再显示组合键映射
        for m in self.mappings:
            desc = f"{m['hotkey']} → {m['op_type']}"
            if m['op_type'] == "发送快捷键":
                desc += f"({m['target_key']})"
            elif m['op_type'] == "发送文本":
                desc += f"({m['text']})"
            else:
                desc += f"({m['param']})"
            self.mapping_list.insert(tk.END, desc)

    def delete_selected(self):
        idx = self.mapping_list.curselection()
        if not idx:
            messagebox.showinfo("提示", "请先选中要删除的映射。")
            return
        idx = idx[0]
        # 判断是单键还是组合键
        if idx < len(self.simple_mappings):
            # 删除单键映射
            key = list(self.simple_mappings.keys())[idx]
            del self.simple_mappings[key]
            self.update_simple_mapping_list()
        else:
            # 删除组合键映射
            m_idx = idx - len(self.simple_mappings)
            self.mappings.pop(m_idx)
        self.update_mapping_list()

    def listen_keys(self):
        for src, dst in self.simple_mappings.items():
            keyboard.remap_key(src, dst)
        def run_program(path):
            try:
                os.startfile(path)
            except Exception:
                subprocess.Popen([path], shell=True)
        def open_file(path):
            os.startfile(path)
        def send_hotkey(keys):
            keyboard.send(keys)
        def send_text(text):
            keyboard.write(text)
        def open_url(url):
            webbrowser.open(url)
        registered = set()
        while True:
            for src, dst in self.simple_mappings.items():
                keyboard.remap_key(src, dst)
            for m in self.mappings:
                key = (m['hotkey'], m['op_type'], m['param'], m['target_key'], m.get('text',""))
                if key in registered:
                    continue
                if m['op_type'] == "运行程序":
                    keyboard.add_hotkey(m['hotkey'], lambda p=m['param']: run_program(p))
                elif m['op_type'] == "打开文件":
                    keyboard.add_hotkey(m['hotkey'], lambda p=m['param']: open_file(p))
                elif m['op_type'] == "发送快捷键":
                    keyboard.add_hotkey(m['hotkey'], lambda k=m['target_key']: send_hotkey(k))
                elif m['op_type'] == "发送文本":
                    keyboard.add_hotkey(m['hotkey'], lambda t=m['text']: send_text(t))
                elif m['op_type'] == "打开网页":
                    keyboard.add_hotkey(m['hotkey'], lambda u=m['param']: open_url(u))
                registered.add(key)
            if keyboard.is_pressed('esc'):
                break
            time.sleep(0.1)

if __name__ == "__main__":
    app = KeyMapperApp()
    app.mainloop()