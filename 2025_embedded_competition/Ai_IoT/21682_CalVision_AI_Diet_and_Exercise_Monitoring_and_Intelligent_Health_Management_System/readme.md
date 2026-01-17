### 作品简介
* 本作品通过Taurus和Pegasus双设备分别检测饮食和运动数据数据，上传华为云后展示在app中。
* 当Taurus多次连续检测到食物后，会将食物图片和食物种类保存在本地，每隔一段时间数据会上传到华为云并解放本地数据资源。用户运动时，Pegasus会将检测到的用户步数上传到华为云。
* 用户在app中输入账号和密码，即可登陆app内部查看个人热量和运动步数，以及用户用食的照片。用户还可以与app中内置的营养师模型对话，得到个人的特色化饮食建议。

### 代码介绍
* code/Pegasus/stepcount_demo/目录下是本作品Hi3861端的主要代码，实现了MPU6050六轴传感器数据检测、整理与上传华为云的功能，具体代码结构如下图所示：
![alt text](code/Photos/image01.png)
* code/Taurus目录下是本作品Hi3516DV300端的主要代码，实现了食物数据的检测+食物数据上传华为云的功能。具体代码结构如下图所示：
![alt text](code/Photos/image02.png)
* 其中food_classify中的代码是Hi3516进行食物检测的代码，ftp_auto中的代码是Hi3516将食物图片与食物种类上传到华为云以及华为云接收Hi3516数据的代码，smp中的代码是Hi3516食物检测主程序运行的代码
![alt text](code/Photos/image03.png)
![alt text](code/Photos/image04.png)
![alt text](code/Photos/image05.png)
* code/App目录下是本作品app端的代码，具体代码结构如下图所示：
![alt text](code/Photos/image06.png)