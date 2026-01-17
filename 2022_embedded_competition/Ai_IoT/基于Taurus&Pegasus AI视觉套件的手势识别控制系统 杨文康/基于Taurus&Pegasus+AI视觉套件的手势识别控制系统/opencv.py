import cv2
import numpy as np
from cvzone.HandTrackingModule import HandDetector  # 手部检测方法
import time
import autopy


wScr, hScr = autopy.screen.size()
wCam, hCam = 1280, 720
pt1, pt2 = (100,100), (1100, 500)   # 虚拟鼠标的移动范围，左上坐标pt1，右下坐标pt2



cap = cv2.VideoCapture(0)
cap.set(3, 1280)
cap.set(4, 720)

pTime = 0  # 设置第一帧开始处理的起始时间

pLocx, pLocy = 0, 0  #

smooth = 4  # 自定义平滑系数，让鼠标移动平缓一些

# （2）接收手部检测方法
detector = HandDetector(mode=False,  # 视频流图像
                        maxHands=1,  # 最多检测一只手
                        detectionCon=0.8,  # 最小检测置信度
                        minTrackCon=0.5)  # 最小跟踪置信度

# （3）处理每一帧图像
while True:

    # 图片是否成功接收、img帧图像
    success, img = cap.read()


    img = cv2.flip(img, flipCode=1)

    # 在图像窗口上创建一个矩形框，在该区域内移动鼠标
    cv2.rectangle(img, pt1, pt2, (0, 255, 255), 5)


    hands, img = detector.findHands(img, flipType=False)  # 上面反转过了，这里就不用再翻转了
    # print(hands)

    # 如果能检测到手那么就进行下一步
    if hands:

        # 获取手部信息hands中的21个关键点信息
        lmList = hands[0]['lmList']


        x1, y1 = lmList[8][0:2]
        x2, y2 = lmList[12][0:2]

        # （5）检查哪个手指是朝上的
        fingers = detector.fingersUp(hands[0])


        # 如果食指竖起且中指弯下，就认为是移动鼠标
        if fingers[1] == 1 and fingers[2] == 0:
            # 开始移动时，在食指指尖画一个圆圈，看得更清晰一些
            cv2.circle(img, (x1, y1), 15, (255, 255, 0), cv2.FILLED)  # 颜色填充整个圆


            # 将食指的移动范围从预制的窗口范围，映射到电脑屏幕范围
            x3 = np.interp(x1, (pt1[0], pt2[0]), (0, wScr))
            y3 = np.interp(y1, (pt1[1], pt2[1]), (0, hScr))


            cLocx = pLocx + (x3 - pLocx) / smooth  # 当前的鼠标所在位置坐标
            cLocy = pLocy + (y3 - pLocy) / smooth


            autopy.mouse.move(cLocx, cLocy)  # 给出鼠标移动位置坐标

            # 更新前一帧的鼠标所在位置坐标，将当前帧鼠标所在位置，变成下一帧的鼠标前一帧所在位置
            pLocx, pLocy = cLocx, cLocy


        # 如果食指竖起且中指弯下，就认为是移动鼠标
        if fingers[1] == 1 and fingers[2] == 0:
            # 计算食指尖和中指尖之间的距离distance,绘制好了的图像img,指尖连线的信息info
            distance, info, img = detector.findDistance((x1, y1), (x2, y2), img)
            # print(distance)

            # 当指间距离小于50（像素距离）就认为是点击鼠标
            if distance < 50:
                # 在食指尖画个绿色的圆，表示点击鼠标
                cv2.circle(img, (x1, y1), 15, (0, 255, 0), cv2.FILLED)

                # 点击鼠标
                autopy.mouse.click()




    cTime = time.time()  # 处理完一帧图像的时间
    fps = 1 / (cTime - pTime)
    pTime = cTime  # 重置起始时间

    # 在视频上显示fps信息，先转换成整数再变成字符串形式，文本显示坐标，文本字体，文本大小
    cv2.putText(img, str(int(fps)), (70, 50), cv2.FONT_HERSHEY_PLAIN, 3, (255, 0, 0), 3)

    # 显示图像，输入窗口名及图像数据
    cv2.imshow('image', img)
    if cv2.waitKey(1) & 0xFF == 27:  # 每帧滞留20毫秒后消失，ESC键退出
        break

# 释放视频资源
cap.release()
cv2.destroyAllWindows()