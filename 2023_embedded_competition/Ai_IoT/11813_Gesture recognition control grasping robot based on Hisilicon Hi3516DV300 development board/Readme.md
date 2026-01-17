## **作品简介** ##
    
> 本作品主要通过Taurus手势识别来控制机械臂进行抓取和分拣操作；
> 
> 当Taurus的摄像头识别到我们做出的剪刀、石头和布三种不同手势时，Taurus会把推理的结果通过串口通信反馈给Pegasus端，Pegasus接收到Taurus传过来的数据进行分析，然后控制舵机，使机械臂对目标物体进行识别，利用机械臂抓取位姿估计方法，使得机械臂夹爪准确到达待抓取目标位置，完成抓取操作。
> 


## **代码介绍** ##
 
> Pegasus目录下是本作品3861端的主要代码，实现了与Taurus之间的串口通信，并控制舵机的功能，具体代码结构如下图所示：
> ![](https://gitee.com/chenyat/hispark/raw/ce43df8d1ab9403f16989b93098addce57985984/Pegasus.png)


> Taurus目录下是本作品Hi3516DV300端的手势识别代码，实现了手部检测和手势分类，并将推理的结果通过串口发送给Pegasus端，具体代码结构如下图所示：
> ![](https://gitee.com/chenyat/hispark/raw/ce43df8d1ab9403f16989b93098addce57985984/Taurus.png)


> code目录下的realsensedetect_orange.py文件是本团队改进的基于SE-InResNet神经网络的目标检测方法，并结合基于图像矩融合深度图的机械臂抓取位姿估计方法，实现六自由度机械臂的抓取和分拣操作。
> ![](https://gitee.com/chenyat/hispark/raw/ce43df8d1ab9403f16989b93098addce57985984/realsensedetect.png)