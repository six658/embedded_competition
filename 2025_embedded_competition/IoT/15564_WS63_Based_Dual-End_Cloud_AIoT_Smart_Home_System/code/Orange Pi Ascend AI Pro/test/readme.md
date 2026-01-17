# 心肺音诊断及BLE换网

#### 样例介绍

运行client_qt.py可辅助WS63进行心肺音诊断边缘计算。

运行ble.py可接收来自WS63的WIFI信息进行香橙派昇腾AIpro换网。

设置client_qt.py和ble.py开机自启动。

#### 可能问题
若相关的python等文件乱码，可复制开源地址处代码到相应程序文件

#### 样例目录

test/
├── 诊断结果文件夹             # 存放python文件产生的诊断结果的文件夹
├── wav文件夹                 # 存放python文件产生的wav音频的文件夹
├── service文件夹             # 存放开机自启动的service文件
├── png文件夹                 # 存放python文件产生的png图片的文件夹
├── pcm                     # 存放python文件产生的原始pcm音频的文件夹
├── env                     # 存放虚拟环境的文件夹
├── QT_IP.txt               # QT连接IP配置文件
├── model_4.tfile           # 4分类模型文件
├── model_2.tfile           # 2分类模型文件
├── extract_bispectrum.py   # 双谱提取脚本
├── client_qt.py            # 与QT界面APP联系的主要程序
└── ble.py                  # 与WS63进行蓝牙通信的主要程序



#### 准备环境

1. 香橙派昇腾AIpro使用ubuntu镜像,通过SSH以root用户远程登录开发板。

2. 将test.zip放在/root/Desktop/目录下，解压test.zip,解压后，cd到/root/Desktop/test/目录下。

3. 在命令行中创建一个虚拟环境，并且激活。(请严格按照以下命令行来，因为python程序用到指定为/root/Desktop/test/env的虚拟环境)
   python3.9 -m venv /root/Desktop/test/env

4. 激活虚拟环境，在虚拟环境中执行 pip install --u pgrade pip 将 pip 包管理器更新到最新版本,然后下载tensorflow==2.10.0、pandas、librosa、matplotlib、numpy==1.26.4、bleak，执行sudo apt install nano安装nano编辑器。



#### 样例运行

1. 并且确保退出虚拟环境。

2. 打开QT_IP.txt，将里面的IP地址替换成 配套软件所在设备的WIFI IP地址。

3. 在命令行按以下步骤设置香橙派开机免密登陆。
   sudo nano /etc/lightdm/lightdm.conf

   在lightdm.conf中添加以下代码

   [SeatDefaults]
   autologin-user=HwHiAiUser
   user-session=lubuntu
   greeter-show-manual-login=true

4. 在命令行执行以下命令将两个service文件放置在系统开机自启动文件目录下
   mv "/root/Desktop/test/service/client_qt.service" /etc/systemd/system/
   mv " /root/Desktop/test/service/ble.service" /etc/systemd/system/

5. 设置client_qt.py和ble.py开机自启动，执行以下命令
   sudo systemctl daemon-reload  # 重新加载配置
   sudo systemctl enable client_qt.service  # 设置开机自启
   sudo systemctl enable ble.service
6. 通过usb接好电子听诊器
7. 重启香橙派。配合WS63和配套的ui_test软件APP,即可进行相应操作。




#### 其他事项
若有疑问，可联系我们。