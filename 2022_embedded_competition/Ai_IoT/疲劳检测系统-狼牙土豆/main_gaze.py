import numpy as np
import torch
import cv2
import time
import os
from model import *
from tools import *
from transform import *
import sys
from socket import *

os.chdir(sys.path[0])

gpu = torch.device("cuda:0" if torch.cuda.is_available() else "cpu")

# 电脑摄像头尺寸: 480*640
height = 480
width = 640

# blazeface模型选择
size = 128

# gaze模型输入计算
gaze_imgsz = (448,448)

# gaze模型眼部输入尺寸
eye_size = 64

# gaze模型选择
my_gaze = False

# 超参设置:移动平均权值、取中位数的帧数
theta = 0.5
interval = 3

test_mode = True
Mode = 'cam'

def __main__():

    print('Load Face Detection Model')

    # 加载blazeface
    if size == 128:
        imgsz = (128,128)
        front_net = BlazeFace().to(gpu)
        front_net.load_weights("blazeface.pth")
        front_net.load_anchors("anchors.npy")
        front_net.min_score_thresh = 0.75
        front_net.min_suppression_threshold = 0.3

    elif size == 256:
        imgsz = (256,256)
        back_net = BlazeFace(back_model=True).to(gpu)
        back_net.load_weights("blazefaceback.pth")
        back_net.load_anchors("anchorsback.npy")

    # 图片参数计算
    shifter = pre_cfg(imgsz,height,width)

    print('Load Gaze Estimator Model')

    # cv2.namedWindow('Face_Detection',cv2.WINDOW_NORMAL | cv2.WINDOW_KEEPRATIO)
    # cv2.resizeWindow('Face_Detection',300,300)

    # transform导入
    face_transform = get_transform()

    eye_transform = get_eye_transform()


    # 加载模型
    if my_gaze:

        # gaze_model = gaze_network_attn()

        # gaze_model = gaze_network_eye()

        gaze_model = gaze_network_eye_diff()

        weights = torch.load('./epoch60_resnet50.pth')

        # gaze_model.load_state_dict(torch.load('./epoch50_eye.pth'))


        # 由于训练时使用多卡训练, 权重的key中会加入module.的前缀
        weight = {}

        for key,value in weights.items():
            key = key[7:]

            weight.update({key:value})

        gaze_model.load_state_dict(weight)

    else:
        gaze_model = gaze_network()

        gaze_model.load_state_dict(torch.load('Gaze_ResNet50.pth'))


    gaze_model.cuda()

    gaze_model.eval()





    if Mode == 'img':

        img_path = '../Game/dataset/data'

        img_list = os.listdir(img_path)
        print(img_list)

        for img in img_list:
            image = cv2.imread(img_path + '/' + img)
            print(img_path+'/'+img)
            pre_image = pre_img(image,shifter)

            start = time.time()

            if size == 128:
                detections = front_net.predict_on_image(pre_image).to('cpu')
            elif size == 256:
                detections = back_net.predict_on_image(pre_image).to('cpu')

            end = time.time()
            print(end-start)

            # print(detections)
            # plot_detections(pre_image, detections)

            # detections 中的框(前四位)为 ymin,xmin,ymax,xmax
            box = size * np.array((detections[0,1],detections[0,0],detections[0,3],detections[0,2]))

            features_points = np.array(size * detections[0,4:16])
            confidence = float(detections[0,-1])
            
            box = undo_resize(box,shifter,size)
            features_points = undo_resize(features_points,shifter,size)

            
            print(box,features_points,confidence,sep='\n')
            draw_feature(image,features_points)   
            
            cv2.imshow('',image[int(box[1]):int(box[3]),int(box[0]):int(box[2]),:])
            cv2.waitKey(0)


    elif Mode == 'cam':

        fourcc = cv2.VideoWriter_fourcc('M','P','4','V')
        Dstvideo = cv2.VideoWriter("./output.mp4",fourcc,12,(448,448),True)

        pitch_list = []
        yaw_list = []

        print('Preparing Camera')

        cap = cv2.VideoCapture(0)

        count = 0

        flag = True

        print('Preparing Socket')

        # tcp_client_socket=socket(AF_INET,SOCK_STREAM)
        # tcp_client_socket.bind(("",12345))
        # tcp_client_socket.listen(128)
        # client_socket,clientAddr=tcp_client_socket.accept()

        print('Entering Main Loop')

        while True:

            count += 1

            # 开始用摄像头读数据，ret返回为true则表示读成功，image为读的图像
            ret, image = cap.read() 
            
            # 如果ret为Flase表示开启摄像头失败，输出"read video error"并退出程序
            if ret is False: 
                print('read video error')
                exit(0)
            
            pre_image = pre_img(image,shifter)

            if test_mode:
                start = time.time()

            if size == 128:
                detections = front_net.predict_on_image(pre_image).to('cpu')
            elif size == 256:
                detections = back_net.predict_on_image(pre_image).to('cpu')

            if test_mode:
                end1 = time.time()
                print('Face Detection: ', end1-start)

            index = 0

            if len(detections) == 0:
                continue

            elif len(detections) > 1:
                # confidence = detections[0,-1]
                area = (detections[0,2] - detections[0,0]) * (detections[0,3] - detections[0,1])

                for i,face in enumerate(detections):
                    # confidence_ = face[-1]
                    area_ = (face[2] - face[0]) * (face[3] - face[1])

                    if area_ > area:
                        index = i


            # print(detections)
            # plot_detections(pre_image, detections)

            # detections 中的框(前四位)为 ymin,xmin,ymax,xmax
            box = size * np.array((detections[index,1],detections[index,0],detections[index,3],detections[index,2]))

            
            # 将 bounding box 与检测到的 landmark 变换回原像素空间
            box = undo_resize(box,shifter,size)
            

            xmin,ymin,xmax,ymax = box
            xmin = int(xmin - 5)
            ymin = int(ymin - 10)
            xmax = int(xmax + 5)
            ymax = int(ymax + 5)

            # print(ymax-ymin, xmax-xmin)

            # if xmin < 0 or ymin < 0 or xmax > width or ymax > height:
            #     print('Face Incomplete!')

            #     if test_mode:
            #         cv2.imshow('Face Incomplete!',image)
            #         cv2.waitKey(200)
            #         cv2.destroyAllWindows()

            #     continue

            # 注意 x 对应 w, y 对应 h, opencv 中对图像维度的定义为:h,w,c

            xmin = int(640//2-224)
            ymin = int(480//2-224)
            xmax = int(640//2+224)
            ymax = int(480//2+224)

            print(xmin,xmax,ymin,ymax)


            # 取出脸部，同时将特征点减去脸部框的偏置
            image_face = image[ymin:ymax,xmin:xmax,:]

            # cv2.imshow('',image_face)
            # cv2.waitKey(0)

            # 对脸部进行变换, 符合 gaze 网络输入
            gaze_shifter = pre_cfg(gaze_imgsz,ymax-ymin,xmax-xmin)
            face_norm = image_face # pre_img(image_face,gaze_shifter)


            # transform, 增加 batch 维, 送至 gpu
            input_face = face_transform(face_norm).unsqueeze(0).to('cuda')

            # (提取眼部并预处理)

            if my_gaze:

                features_points = np.array(size * detections[0,4:16])
                confidence = float(detections[0,-1])

                features_points = undo_resize(features_points,shifter,size)

                 # 取出眼部 landmark 坐标, (x,y)(w,h)
                left_eye = np.array([features_points[0], features_points[1]]).astype(np.int16)
                right_eye = np.array([features_points[2], features_points[3]]).astype(np.int16)

                # 眼部坐标减去脸部偏置
                left_eye = (left_eye - np.array([xmin, ymin])).astype(np.int16)

                right_eye = (right_eye - np.array([xmin, ymin])).astype(np.int16)

                    
                # 验证双眼检测是否正确
                '''
                image_face = cv2.circle(image_face,left_eye,radius=5,color=(255,0,0),thickness=-1)

                image_face = cv2.circle(image_face,right_eye,radius=5,color=(0,255,0),thickness=-1)

                cv2.imshow('Face',image_face)

                cv2.waitKey(0)
                '''

                # 同样需要对眼部点的坐标进行变换, 然后便可以在变换后的脸部中取眼部图像区域
                # 好处是脸部大小被标准化之后其对应的眼部像素大小也可以固定

                r, new_unpad,top,bottom,left,right = gaze_shifter

                left_eye = (left_eye * r + left).astype(np.uint16) 
                right_eye = (right_eye * r + top).astype(np.uint16)

                # 验证脸部和眼部坐标的变换是否正确
                '''
                face_norm = cv2.circle(face_norm,left_eye,radius=5,color=(255,0,0),thickness=-1)

                face_norm = cv2.circle(face_norm,right_eye,radius=5,color=(0,255,0),thickness=-1)

                cv2.imshow('Norm',face_norm)
                cv2.imshow('Face Incomplete!',image)

                cv2.waitKey(0)
                '''

                # 使用固定的像素值提取眼部的前提：全脸像素尺寸为448*448, 随后便可选取128*128作为眼部区域(- 64 : + 64)
                # 但检测到的人脸不一定为448,甚至不一定为正方形,故需要再之前对其resize

                # 提取眼部区域, 注意opencv中的通道数:h,w,c, 即(y,x,:)
                left_eye_image = face_norm[left_eye[1]-eye_size:left_eye[1]+eye_size, left_eye[0]-eye_size: left_eye[0]+eye_size, :]

                right_eye_image = face_norm[right_eye[1]-eye_size:right_eye[1]+eye_size, right_eye[0]-eye_size: right_eye[0]+eye_size, :]

                # 验证眼部区域提取是否正确
                '''
                cv2.imshow('Left_Eye',left_eye_image)

                cv2.imshow('Right_Eye',right_eye_image)

                cv2.waitKey(0)
                '''

                
                input_left = eye_transform(left_eye_image).unsqueeze(0).to('cuda')

                input_right = eye_transform(right_eye_image).unsqueeze(0).to('cuda')

            
            # print(face_norm.shape, left_eye_image.shape, right_eye_image.shape)

            if test_mode:
                end2 = time.time()
                print('Face Pre: ', end2-start)


            # inference
            # gaze = gaze_model(input_face, input_left, input_right)

            if my_gaze:
                gaze = gaze_model(input_face, input_left, input_right)
            else:
                gaze = gaze_model(input_face)


            if test_mode:

                end3 = time.time()
                print('Gaze Estimation: ', end3-start)

            pred_gaze_np = gaze[0].cpu().data.numpy()

            

            pitch, yaw = pred_gaze_np

            # cv2.imwrite('{:.2f}'.format(pitch)+'_'+'{:.2f}'.format(yaw)+'.jpg', face_norm)



            if flag:
                pitch_last = pitch
                yaw_last = yaw

            pitch = (1-theta) * pitch_last + theta * pitch

            yaw = (1-theta) * yaw_last + theta * yaw

            pitch_last = pitch

            yaw_last = yaw

            pitch_list.append(pitch)

            yaw_list.append(yaw)

            if count % interval == 0:

                x = np.floor(100 * np.median(np.array(pitch_list)))
                y = np.floor(100 * np.median(np.array(yaw_list)))

                pitch_list.clear()
                yaw_list.clear()

            # x = np.sin(yaw) * np.cos(pitch)
            # y = np.sin(pitch)

                x = np.floor(100*pitch)
                y = np.floor(100*yaw)
                print(str(x))
                print(str(y))

                '''将x和y传到你那边就行'''

                # client_socket.send(( (str((int)(x))+'&') + (str((int)(y))+'&') ).encode("ASCii"))

                direction = 'no'

                # if x >= -45 and y >= -15 and y <= 15:
                #     # up
                #     direction = 'up'
                #     print('up')
                #     pass

                # elif x <= -50 and y >= -15 and y <= 15:
                #     # up
                #     direction = 'down'
                #     print('down')
                #     pass

                # elif y <= -15 and x <= -35 and x >= -55:
                #     # left
                #     direction = 'left'
                #     print('left')
                #     pass

                # elif y >= -15 and x <= -35 and x >= -55:
                #     # right
                #     direction = 'right'
                #     print('right')
                #     pass

                if test_mode:

                    face_patch_gaze = draw_gaze(face_norm, pred_gaze_np)  # draw gaze direction on the normalized face image

                    cv2.imshow('output', face_patch_gaze)
                    Dstvideo.write(face_patch_gaze)

                if cv2.waitKey(1) & 0xFF == 27:       # 按ESC退出
                    break

        # 释放摄像头与视频输出
        cap.release()
        Dstvideo.release()

        # 结束所有窗口
        cv2.destroyAllWindows() 

__main__()
