import os
import pickle
os.environ["KMP_DUPLICATE_LIB_OK"]="TRUE"
import torch
import time
import numpy as np
device = torch.device("cuda:0" if torch.cuda.is_available() else "cpu")
import tkinter as tk
import tkinter.messagebox
import ttkbootstrap as ttk
from ttkbootstrap.constants import *
from PIL import Image,ImageTk

from pathlib import Path
from itertools import cycle
import ttkbootstrap as ttk
from ttkbootstrap.constants import *
from PIL import Image, ImageTk, ImageSequence
import json

from PIL import Image
from torchvision import transforms
import matplotlib.pyplot as plt

from vit_model import vit_base_patch16_224 as create_model


# 根窗口
root = ttk.Window(title='智能故障诊断软件',size=(800,500), minsize=(0,0), maxsize=(1920,1080), resizable=None, alpha=1.0,)



#  登录窗口
wlogin = tk.Frame(root, width=1500, height=500, )
wlogin.pack()
#root.title('欢迎登录')
im_root = ImageTk.PhotoImage(Image.open('one.png'))
canvas_root = tk.Canvas(wlogin, width=1500, height=500)
canvas_root.create_image(280, 130, image=im_root)
canvas_root.place(x=120, y=60)

ttk.Label(wlogin, text='用户名:',font=('楷体', 15), ).place(x=260, y=350)
ttk.Label(wlogin, text='密码:',font=('楷体', 15), ).place(x=260, y=390)
ttk.Label(wlogin, text='基于深度学习的智能故障诊断软件',font=('楷体', 25), ).place(x=128, y=15)
root.resizable(False,False)   #让窗口不可更改大小
#  设置用户名输入
varu = tk.StringVar()
enterUername = ttk.Entry(wlogin, textvariable=varu,)
enterUername.place(x=330, y=350)

# 设置密码输入
varp= tk.StringVar()
enterp= ttk.Entry(wlogin, textvariable=varp, show='*')
enterp.place(x=330, y=390)



# 登录函数
def usr_log_in():
    # 输入框获取用户名密码
    usr_name = enterUername.get()
    usr_pwd = enterp.get()
    # 从本地字典获取用户信息，如果没有则新建本地数据库
    try:
        with open('usr_info.pickle', 'rb') as usr_file:
            usrs_info = pickle.load(usr_file)
    except FileNotFoundError:
        with open('usr_info.pickle', 'wb') as usr_file:
            usrs_info = {'admin': 'admin'}
            pickle.dump(usrs_info, usr_file)
    # 判断用户名和密码是否匹配
    if usr_name in usrs_info:
        if usr_pwd == usrs_info[usr_name]:
            wlogin.pack_forget()
            w.pack()
            w0.pack()
            w2.pack()
            w3.pack()
            w4.pack()

        else:
            tk.messagebox.showerror(message='密码错误')
    # 用户名密码不能为空
    elif usr_name == '' or usr_pwd == '':
        tk.messagebox.showerror(message='用户名或密码为空')
    # 不在数据库中弹出是否注册的框
    else:
        is_signup = tk.messagebox.askyesno('欢迎', '您还没有注册，是否现在注册')
        if is_signup:
            usr_sign_up()



# 注册函数
def usr_sign_up():
    # 确认注册时的相应函数
    def signtowcg():
        # 获取输入框内的内容
        nn = new_name.get()
        np = new_pwd.get()
        npf = new_pwd_confirm.get()

        # 本地加载已有用户信息,如果没有则已有用户信息为空
        try:
            with open('usr_info.pickle', 'rb') as usr_file:
                exist_usr_info = pickle.load(usr_file)
        except FileNotFoundError:
            exist_usr_info = {}

            # 检查用户名存在、密码为空、密码前后不一致
        if nn in exist_usr_info:
            tk.messagebox.showerror('错误', '用户名已存在')
        elif np == '' or nn == '':
            tk.messagebox.showerror('错误', '用户名或密码为空')
        elif np != npf:
            tk.messagebox.showerror('错误', '密码前后不一致')
        # 注册信息没有问题则将用户名密码写入数据库
        else:
            exist_usr_info[nn] = np
            with open('usr_info.pickle', 'wb') as usr_file:
                pickle.dump(exist_usr_info, usr_file)
            tk.messagebox.showinfo('欢迎', '注册成功')
            # 注册成功关闭注册框
            window_sign_up.destroy()

    # 新建注册界面
    window_sign_up = tk.Toplevel()
    window_sign_up.geometry('350x200')
    window_sign_up.title('注册')
    # 用户名变量及标签、输入框

    new_name = tk.StringVar()
    tk.Label(window_sign_up, text='用户名：').place(x=10, y=10)
    tk.Entry(window_sign_up, textvariable=new_name).place(x=150, y=10)
    # 密码变量及标签、输入框
    new_pwd = tk.StringVar()
    tk.Label(window_sign_up, text='请输入密码：').place(x=10, y=50)
    tk.Entry(window_sign_up, textvariable=new_pwd, show='*').place(x=150, y=50)
    # 重复密码变量及标签、输入框
    new_pwd_confirm = tk.StringVar()
    tk.Label(window_sign_up, text='请再次输入密码：').place(x=10, y=90)
    tk.Entry(window_sign_up, textvariable=new_pwd_confirm, show='*').place(x=150, y=90)
    # 确认注册按钮及位置
    bt_confirm_sign_up = tk.Button(window_sign_up, text='确认注册',
                                   command=signtowcg)
    bt_confirm_sign_up.place(x=150, y=130)

# 设置登录按钮
zhucebut = ttk.Button(wlogin,text='注册',width=15,command=lambda :usr_sign_up()).place(x=230, y=440)

yes2denglu = ttk.Button(wlogin,text='登录',width=15,command=lambda :usr_log_in()).place(x=450, y=440)

def mainui():
  #  w.pack_forget()
    w3.pack_forget()
    w4.pack_forget()
    w.pack()
def jieshao():
  #  w.pack_forget()
    w3.pack_forget()
    w4.pack_forget()
    w0.pack_forget()
    w2.pack()

def shibie():  # 2.2 跳转2.2-1
   # w.pack_forget()
    w2.pack_forget()
    w3.pack_forget()
    w0.pack_forget()
    w4.pack()

def shengcheng():
    w2.pack_forget()
    w4.pack_forget()
    w0.pack_forget()
    w3.pack()

def tuichu():
    a = tk.messagebox.askokcancel(title='提示', message='是否确定要退出本软件吗？',)
    if a == 1:
        root.quit()

#样本比较
def YBBJ(lable):
    file_R = os.path.join('真实样本',lable)
    file_G = os.path.join('生成样本',lable)
    n = len(file_R)
    m = len(file_G)
    idm = np.random.randint(0,m)
    ind = np.random.randint(0, n)
    img_list_G = os.listdir(file_G)
    img_list_R = os.listdir(file_R)
    img_dir_G = os.path.join(file_G,img_list_G[idm])
    img_dir_R = os.path.join(file_R,img_list_R[ind])
    im_G = Image.open(img_dir_G).resize((150,150))
    im_R = Image.open(img_dir_R).resize((150,150))
    imagefile_R = ImageTk.PhotoImage(im_R)
    RL.config(image=imagefile_R)
    RL.image = imagefile_R
    imagefile_G = ImageTk.PhotoImage(im_G)
    GL.config(image=imagefile_G)
    GL.image = imagefile_G
    tk.Label(w3,text="真实样本",width=10).place(x=130,y=360)
    tk.Label(w3,text="生成样本",width=10).place(x=410,y=360)

def update_time():
    current_time = time.strftime("%Y-%m-%d %H:%M:%S")
    time_label.config(text=current_time)
    time_label.after(1000, update_time)


#  功能窗口 左侧功能区
w = ttk.Frame(root, width=800, height=75, bootstyle=INFO)
w.pack(side=tk.TOP)


# 创建标签
time_label = ttk.Label(w, text="",bootstyle=INFO, font=("Arial", 24))
# 更新时间
update_time()
time_label.place(x=246, y=15, height=40)
JS = ttk.Button(w,text='使用帮助',width=10,bootstyle=PRIMARY,command=lambda :jieshao())
JS.place(x=5, y=15, height=40)  # hit_me()就是你点击就会运行的程序
SC = ttk.Button(w,text='数据展示',width=10,bootstyle=PRIMARY,command=lambda :shengcheng())
SC.place(x=124, y=15, height=40)  # hit_me()就是你点击就会运行的程序
SB = ttk.Button(w,text='故障诊断',width=10,bootstyle=PRIMARY,command=lambda :shibie())
SB.place(x=580, y=15,height=40)  # hit_me()就是你点击就会运行的程序
tuichuruanjian = ttk.Button(w,text='安全退出',width=10,bootstyle=PRIMARY,command=tuichu)  # hit_me()就是你点击就会运行的程序
tuichuruanjian.place(x=700, y=15, height=40)
#窗口0
w0 = ttk.Frame(root, width=800, height=500)
w0.pack(side=tk.RIGHT)
image_file1 = tk.PhotoImage(file='welcomen1.png')
tk.Label(w0,image=image_file1,width=805,height=500).place(x=-4, y=-50)

class AnimatedGif(ttk.Frame):       #设置GIF图
    def __init__(self, master):
        super().__init__(master, width=400, height=300)

        # open the GIF and create a cycle iterator
        file_path = Path(__file__).parent / "gundong1.gif"
        with Image.open(file_path) as im:
            # create a sequence
            sequence = ImageSequence.Iterator(im)
            images = [ImageTk.PhotoImage(s) for s in sequence]
            self.image_cycle = cycle(images)

            # length of each frame
            self.framerate = im.info["duration"]

        self.img_container = ttk.Label(self, image=next(self.image_cycle))
        self.img_container.pack(fill="both", expand="yes")
        self.after(self.framerate, self.next_frame)

    def next_frame(self):
        """Update the image for each frame"""
        self.img_container.configure(image=next(self.image_cycle))
        self.after(self.framerate, self.next_frame)
# 窗口2  使用说明
w2 = ttk.Frame(root, width=800, height=500)
w2.pack(side=tk.RIGHT)
gif2 = AnimatedGif(w2)
gif2.place(x=550,y=50)
# image_file2 = tk.PhotoImage(file='welcome.gif')
# tk.Label(w2,image=image_file2,width=800,height=500).place(x=0, y=0)
tk.Label(w2,text='欢迎使用本软件，本软件的核心功能包括以下两部分：',font=("Arial", 12)).place(x=10, y=100)
tk.Label(w2,text='1.数据预处理模块：使用STFT将一维故障信号转换为时频图',font=("Arial", 12)).place(x=10, y=200)
tk.Label(w2,text='2.数据生成与故障诊断模块：通过条件对抗生成网络对小样本数据集进行扩充，并采用Swin ',font=("Arial", 12)).place(x=10, y=300 )
tk.Label(w2,text='Transformer进行故障分类',font=("Arial", 12)).place(x=15, y=350 )

class AnimatedGif(ttk.Frame):       #设置GIF图
    def __init__(self, master):
        super().__init__(master, width=400, height=300)

        # open the GIF and create a cycle iterator
        file_path = Path(__file__).parent / "shujuzhanshi.gif"
        with Image.open(file_path) as im:
            # create a sequence
            sequence = ImageSequence.Iterator(im)
            images = [ImageTk.PhotoImage(s) for s in sequence]
            self.image_cycle = cycle(images)

            # length of each frame
            self.framerate = im.info["duration"]

        self.img_container = ttk.Label(self, image=next(self.image_cycle))
        self.img_container.pack(fill="both", expand="yes")
        self.after(self.framerate, self.next_frame)

    def next_frame(self):
        """Update the image for each frame"""
        self.img_container.configure(image=next(self.image_cycle))
        self.after(self.framerate, self.next_frame)
#  窗口3  数据生成
w3 = tk.Frame(root, width=800, height=500)
w3.pack()
gif3 = AnimatedGif(w3)
gif3.place(x=520,y=50)
labels = tk.StringVar()
ttk.Radiobutton(w3, text="正常", variable=labels,value='NORMAL',).place(x=250, y=10)
ttk.Radiobutton(w3, text="内圈故障",variable=labels, value='IR',).place(x=250, y=30)
ttk.Radiobutton(w3, text="外圈故障",variable=labels, value='OR',).place(x=250, y=50)
ttk.Radiobutton(w3, text="滚珠故障",variable=labels, value='BALL',).place(x=250, y=70)
ttk.Label(w3,text='请选择类别',width=10).place(x=100, y=40)
ttk.Button(w3,text='样本比较',width=10,bootstyle=DANGER,command=lambda :YBBJ(labels.get())).place(x=420, y=40)

RL = tk.Label(w3)
RL.place(x=100, y=200)
GL = tk.Label(w3)
GL.place(x=380, y=200)




def shujuSM():  # 数据说明弹窗
    tk.messagebox.showinfo(title='数据说明', message='测数据包含正常、外圈故障、内圈故障、滚珠故障四种状态，首先导入训练好的Swin Transformer模型，再输入测试样本编号进行测试')

def daoruMX():
    device = torch.device("cuda:0" if torch.cuda.is_available() else "cpu")
    # create model
    tk.messagebox.showinfo(title='模型导入提示', message='模型导入中...')

    # load model weights
    model_weight_path = "model-29.pth"
    model.load_state_dict(torch.load(model_weight_path, map_location=device))
    tk.messagebox.showinfo(title='模型导入提示', message='模型导入成功')


def guzhangSB(idx):
    file= os.path.join('test', idx+'.png')
    file_img=Image.open(file).resize((150,150))
    imagefile = ImageTk.PhotoImage(file_img)
    zhanshi.config(image=imagefile)
    zhanshi.image = imagefile
    # load image
    data_transform = transforms.Compose(
        [
            transforms.ToTensor(),
        ])
    img_c = Image.open(file).convert('RGB')
    img = data_transform(img_c)
    # expand batch dimension
    img = torch.unsqueeze(img, dim=0)
    model.eval()
    with torch.no_grad():
        # predict class
        output = torch.squeeze(model(img.to(device))).cpu()
        predict = torch.softmax(output, dim=0)
        predict_cla = torch.argmax(predict).numpy()
        lables=['滚珠故障','内圈故障','正常','外圈故障']
        JG = ttk.Label(w4,text=f'{idx}号测试样本诊断结果为{lables[predict_cla]}',font=('宋体', 15),bootstyle=DANGER)
        JG.place(x=115,y=330)


class AnimatedGif(ttk.Frame):       #设置GIF图
    def __init__(self, master):
        super().__init__(master, width=400, height=300)

        # open the GIF and create a cycle iterator
        file_path = Path(__file__).parent / "defect.gif"
        with Image.open(file_path) as im:
            # create a sequence
            sequence = ImageSequence.Iterator(im)
            images = [ImageTk.PhotoImage(s) for s in sequence]
            self.image_cycle = cycle(images)

            # length of each frame
            self.framerate = im.info["duration"]

        self.img_container = ttk.Label(self, image=next(self.image_cycle))
        self.img_container.pack(fill="both", expand="yes")
        self.after(self.framerate, self.next_frame)

    def next_frame(self):
        """Update the image for each frame"""
        self.img_container.configure(image=next(self.image_cycle))
        self.after(self.framerate, self.next_frame)
# 窗口4 故障诊断
w4 = tk.Frame(root, width=800, height=500)
w4.pack()
gif4 = AnimatedGif(w4)
gif4.place(x=550,y=50)
model = create_model(num_classes=4).to(device)

ttk.Button(w4,text='数据说明',width=10,bootstyle=INFO,command=shujuSM).place(x=150, y=40)
ttk.Button(w4,text='导入模型',width=10,bootstyle=INFO,command=lambda :daoruMX()).place(x=350, y=40)
ttk.Label(w4, text='请输入测试样本编号(0~288)：').place(x=100, y=380)
var_idx = tk.StringVar()
enter_idx = ttk.Entry(w4, width=3,textvariable=var_idx,)
enter_idx.place(x=300, y=375)
ttk.Button(w4,text='故障识别',width=10,bootstyle=PRIMARY,command=lambda :guzhangSB(enter_idx.get())).place(x=390, y=375)
zhanshi = tk.Label(w4)
zhanshi.place(x=220,y=130)

root.mainloop()
