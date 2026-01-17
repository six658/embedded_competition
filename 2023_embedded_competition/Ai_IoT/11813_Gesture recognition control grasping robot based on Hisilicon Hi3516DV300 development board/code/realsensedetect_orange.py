import argparse
import os
import shutil
import time
from pathlib import Path

import cv2
import torch
import torch.backends.cudnn as cudnn
from numpy import random
import numpy as np
import pyrealsense2 as rs

from models.experimental import attempt_load
from utils.general import (
    check_img_size, non_max_suppression, apply_classifier, scale_coords,
    xyxy2xywh, plot_one_box, strip_optimizer, set_logging)
from utils.torch_utils import select_device, load_classifier, time_synchronized
from utils.datasets import letterbox
import time
import jkrc

from bunker_serial import _Getch
import threading
import os
import serial.tools.list_ports
import time
import numpy as np
import connect

flag = 0
getch = _Getch()
# port = serial.Serial("COM5",115200)
def Straight_rotation(speed:float, rotation:float):
    buffer = [0] * 11
    buffer[0] = 0xAA
    buffer[1] = 0xAA
    buffer[2] = 0x2A
    buffer[3] = 0x04
    buffer[4] = np.int16(speed * 1000) & 0xFF
    buffer[5] = np.int16(speed * 1000) >> 8 & 0xFF
    buffer[6] = np.int16(rotation * 1000) & 0xFF
    buffer[7] = np.int16(rotation * 1000) >> 8 & 0xFF
    check = 0
    for i in range(8):
        check = check + buffer[i]
    buffer[8] = check&0xFF
    buffer[9] = 0x0D
    buffer[10] = 0x0A
    return buffer


def rotation_xRad(portHandle, Rad:float, rotation:float = np.pi/10): #以8s转一圈的速度选择rotation/2/pi圈 单位为弧度
    wait_time = abs(Rad/rotation)
    if(Rad<0):
        rotation = -rotation
    buffer = Straight_rotation(0, rotation)
    for i in np.arange(0, 816*Rad/np.pi):
        portHandle.write(bytes(buffer))
        time.sleep(0.01)
    buffer = Straight_rotation(0, 0)
    portHandle.write(bytes(buffer))


def bunker_move_meter(portHandle, meter:float, speed:float=0.2, rotation:float=0):
    wait_time = abs(meter/speed)
    if(meter<0):
        speed = -speed
    buffer = Straight_rotation(speed, 0)
    for i in np.arange(0.0, 230*meter):
        portHandle.write(bytes(buffer))
        time.sleep(0.01)
    buffer = Straight_rotation(0, 0)
    portHandle.write(bytes(buffer))
""" 底盘运动 """

 
def control():
    global flag
    while True:
        a = getch()
        if a == b" ":
            if flag == 0:
                flag=1
            else:
                flag=0
        elif a == b"\r":
            buffer = Straight_rotation(0, 0)
            port.write(bytes(buffer))
            os._exit(0)
        else:
            pass





def reset(): # 复位
    print("开始复位")

    print('...............................................................................................................................')
    ls = [0, 90, -90, -180, 90, -180]  # first
    ret_joint_pos=(PI * np.array(ls) / 180.0).tolist()
    robot.joint_move(joint_pos=ret_joint_pos, move_mode=ABS, is_block=True, speed=5)  # 绝对运动
    time.sleep(2)
    robot.set_digital_output(IO_TOOL, 1, 0)
    print("复位结束")

    return


def line_mv(x,y,z,speed=10):
    tcp_pos=[y,-x,z, 0, 0, 0]
    robot.linear_move(tcp_pos, INCR, True, speed)
    return

def nijie(x,y,z):
    '''
        cartesian_pose:目标末端位姿  list   [x,y,z,rx,ry,rz]  rx,ry,rz弧度制
        [9.232,415.073,505.980,-110.786*PI/180,89.572*PI/180,-21.316*PI/180]
    '''
    ret=robot.get_joint_position()
    ref_pos=ret[1]

    ret=robot.get_tcp_position()
    now_tcp_pos=ret[1]
    print("当前位姿",now_tcp_pos)
    cartesian_pose=[x,y,z,now_tcp_pos[3],now_tcp_pos[4],now_tcp_pos[5]]
    print("目标位姿",cartesian_pose)
    ret = robot.kine_inverse(ref_pos,cartesian_pose)
    print('ret[1]',ret[1])
    joint_pos=list(ret[1])
    print("逆解运动开始")
    robot.joint_move(joint_pos=joint_pos,
                     move_mode=0,
                     is_block=True,
                     speed=1)
    print("逆解运动结束")

    line_mv(0,40, 0, 20)
    robot.set_digital_output(IO_TOOL, 1, 1)
    time.sleep(3)
    line_mv(0,-40, 0, 20)
    reset()
    global nijie_flag
    nijie_flag = 1
    print('整体运动结束')

    return


''' 
获取对齐图像帧与相机参数
'''
def get_aligned_images(pipeline,align):

    frames = pipeline.wait_for_frames()     # 等待获取图像帧，获取颜色和深度的框架集
    aligned_frames = align.process(frames)      # 获取对齐帧，将深度框与颜色框对齐

    aligned_depth_frame = aligned_frames.get_depth_frame()      # 获取对齐帧中的的depth帧
    aligned_color_frame = aligned_frames.get_color_frame()      # 获取对齐帧中的的color帧

    #### 获取相机参数 ####
    depth_intrin = aligned_depth_frame.profile.as_video_stream_profile().intrinsics     # 获取深度参数（像素坐标系转相机坐标系会用到）
    color_intrin = aligned_color_frame.profile.as_video_stream_profile().intrinsics     # 获取相机内参


    #### 将images转为numpy arrays ####
    img_color = np.asanyarray(aligned_color_frame.get_data())       # RGB图
    img_depth = np.asanyarray(aligned_depth_frame.get_data())       # 深度图（默认16位）

    return color_intrin, depth_intrin, img_color, img_depth, aligned_depth_frame

''' 
获取随机点三维坐标
'''
def get_3d_camera_coordinate(depth_pixel, aligned_depth_frame, depth_intrin):
    x = depth_pixel[0]
    y = depth_pixel[1]
    dis = aligned_depth_frame.get_distance(x, y)        # 获取该像素点对应的深度
    # print ('depth: ',dis)       # 深度单位是m
    camera_coordinate = rs.rs2_deproject_pixel_to_point(depth_intrin, depth_pixel, dis)
    # print ('camera_coordinate: ',camera_coordinate)
    print("3D检测输入的参数", "depth_pixel", depth_pixel, "aligned_depth_frame", aligned_depth_frame, 'depth_intrin',
          depth_intrin)
    print("在3D位姿检测当中的参数", "x", x, "y", y, "dis", dis, "camera_coordinate", camera_coordinate)
    return dis, camera_coordinate

def detect(save_img=False):
    out, source, weights, view_img, save_txt, imgsz = \
        opt.save_dir, opt.source, opt.weights, opt.view_img, opt.save_txt, opt.img_size

    webcam = source == '0' or source.startswith(('rtsp://', 'rtmp://', 'http://')) or source.endswith('.txt')

    # Initialize
    set_logging()

    device = select_device(opt.device)
    if os.path.exists(out):  # output dir
        shutil.rmtree(out)  # delete dir
    os.makedirs(out)  # make new dir
    half = device.type != 'cpu'  # half precision only supported on CUDA

    # Load model
    #model = attempt_load(weights, map_location=device)  # load FP32 model  加载模型

    imgsz = check_img_size(imgsz, s=model.stride.max())  # check img_size
    if half:
        model.half()  # to FP16
    # Set Dataloader
    vid_path, vid_writer = None, None
    view_img = True
    cudnn.benchmark = True  # set True to speed up constant image size inference
    #dataset = LoadStreams(source, img_size=imgsz)

    # Get names and colors
    names = model.module.names if hasattr(model, 'module') else model.names

    colors = [[random.randint(0, 255) for _ in range(3)] for _ in range(len(names))]

    # Run inference
    t0 = time.time()
    img = torch.zeros((1, 3, imgsz, imgsz), device=device)  # init img
    _ = model(img.half() if half else img) if device.type != 'cpu' else None  # run once
    pipeline = rs.pipeline()
    # 创建 config 对象：
    config = rs.config()
    # config.enable_stream(rs.stream.depth, 640, 480, rs.format.z16, 30)
    #config.enable_stream(rs.stream.depth, 640, 480, rs.format.z16, 60)
    #config.enable_stream(rs.stream.color, 640, 480, rs.format.bgr8, 60)

    config.enable_stream(rs.stream.depth, 640, 480, rs.format.z16, 30)
    config.enable_stream(rs.stream.color, 640, 480, rs.format.bgr8, 30)

    # Start streaming
    pipeline.start(config)
    align = rs.align(rs.stream.color)
    global nijie_flag
    wait_time = 0
    while True:
        color_intrin, depth_intrin, img_color, img_depth, aligned_depth_frame = get_aligned_images(pipeline, align)
        start = time.time()
        # Wait for a coherent pair of frames（一对连贯的帧）: depth and color
        frames = pipeline.wait_for_frames()
        frames = align.process(frames)
        # depth_frame = frames.get_depth_frame()
        depth_frame = frames.get_depth_frame()
        color_frame = frames.get_color_frame()
        color_image = np.asanyarray(color_frame.get_data())
        depth_image = np.asanyarray(depth_frame.get_data())
        mask = np.zeros([color_image.shape[0], color_image.shape[1]], dtype=np.uint8)
        mask[0:480, 320:640] = 255

        sources = [source]
        imgs = [None]
        path = sources
        imgs[0] = color_image
        im0s = imgs.copy()
        img = [letterbox(x, new_shape=imgsz)[0] for x in im0s]
        img = np.stack(img, 0)
        img = img[:, :, :, ::-1].transpose(0, 3, 1, 2)  # BGR to RGB, to 3x416x416, uint8 to float32
        img = np.ascontiguousarray(img, dtype=np.float16 if half else np.float32)
        img /= 255.0  # 0 - 255 to 0.0 - 1.0

        # Get detections
        img = torch.from_numpy(img).to(device)
        if img.ndimension() == 3:
            img = img.unsqueeze(0)
        t1 = time_synchronized()
        pred = model(img, augment=opt.augment)[0]

        # Apply NMS
        pred = non_max_suppression(pred, opt.conf_thres, opt.iou_thres, classes=opt.classes, agnostic=opt.agnostic_nms)
        t2 = time_synchronized()
        predict = pred[0]

        print("预测的结果是", predict)
        if predict != None:
            print("预测的结果的大小是", predict.shape[0])
        else:
            wait_time += 1
            print(wait_time)
            if wait_time >= 3:
                break

        if predict != None :
            for i in range(predict.shape[0]):
                xyxy=predict[i,:4]
                print('xyxy is ',xyxy,'end')


                mid_x = (xyxy[0] + xyxy[2]) / 2
                mid_x = mid_x
                mid_y = (xyxy[1] + xyxy[3]) / 2
                mid_y = mid_y
                mid_piont = []
                mid_piont.append(mid_x)
                mid_piont.append(mid_y)
                print(mid_piont)

                depth_pixel = [int(mid_piont[0]), int(mid_piont[1])]  # 设置随机点，以相机中心点为例
                dis, camera_coordinate = get_3d_camera_coordinate(depth_pixel, aligned_depth_frame, depth_intrin)
                print('depth: ', dis)  # 深度单位是m
                print('camera_coordinate: ', camera_coordinate)

                x_add, y_add = camera_coordinate[0] * 1000, camera_coordinate[1] * 1000
                res = robot.get_tcp_position()[1]
                print(res)
                move_add = dis * 1000

                if camera_coordinate==[0,0,0] :
                    continue

                nijie(x=res[0] + move_add-80, y=res[1] -x_add+25 , z=res[2] - y_add +85)



        else:
            reset()

        print("----------")

    print('Done. (%.3fs)' % (time.time() - t0))


if __name__ == '__main__':

    weights='best_3_20.pt'
    device=select_device('')
    model = attempt_load(weights, map_location=device)

    port_com = "COM6"
    connect_arm = connect.User(port_com)
    print("串口打开成功")
    listen_serial = connect.ListenSerial(0, connect_arm.__port_to_arm__)
    print("串口监听初始化成功")
    listen_serial.start()
    print("串口监听打开完毕")
    temp_swc = connect_arm.ArmAllData["bunker"]["remote control"]["swc"]
    connect_arm.SetBunkerReport(True, False, False, False)
    print("系统初始化完毕")
    robot = jkrc.RC("10.5.5.100")  # 返回一个机器人对象
    robot.login()  # 登录
    PI = 3.1415926
    ABS = 0  # 绝对运动
    INCR = 1  # 增量运动
    IO_TOOL = 1

    x_add = 0
    y_add = 0
    z_add = 0
    tcp_pos = [x_add, y_add, z_add, 0, 0, 0]

    reset()
    robot.set_digital_output(IO_TOOL, 1, 0)


    parser = argparse.ArgumentParser()
    parser.add_argument('--weights', nargs='+', type=str, default='best_3_20.pt', help='model.pt path(s)')
    parser.add_argument('--source', type=str, default='inference/images', help='source')  # file/folder, 0 for webcam
    parser.add_argument('--img-size', type=int, default=640, help='inference size (pixels)')
    parser.add_argument('--conf-thres', type=float, default=0.25, help='object confidence threshold')
    parser.add_argument('--iou-thres', type=float, default=0.45, help='IOU threshold for NMS')
    parser.add_argument('--device', default='', help='cuda device, i.e. 0 or 0,1,2,3 or cpu')
    parser.add_argument('--view-img', action='store_true', help='display results')
    parser.add_argument('--save-txt', action='store_true', help='save results to *.txt')
    parser.add_argument('--save-conf', action='store_true', help='save confidences in --save-txt labels')
    parser.add_argument('--save-dir', type=str, default='inference/output', help='directory to save results')
    parser.add_argument('--classes', nargs='+', type=int, help='filter by class: --class 0, or --class 0 2 3')
    parser.add_argument('--agnostic-nms', action='store_true', help='class-agnostic NMS')
    parser.add_argument('--augment', action='store_true', help='augmented inference')
    parser.add_argument('--update', action='store_true', help='update all models')
    opt = parser.parse_args()
    print(opt)
    #threading.Thread(target=hanshu1).start()
    #threading.Thread(target=hanshu2).start()

    while True:
        if (len(listen_serial.date_receive_buffer) > 0):
            temp = listen_serial.date_receive_buffer[0]
            listen_serial.date_receive_buffer.pop(0)
            connect_arm.DataDecode(temp)
            print(connect_arm.ArmAllData["bunker"]["remote control"]["swc"])
            if (connect_arm.ArmAllData["bunker"]["remote control"]["swc"] == "down"):
                bunker_move_meter(connect_arm.__port_to_arm__, 1, 0.2, 0)
                with torch.no_grad():  # 一个上下文管理器，被该语句wrap起来的部分将不会track梯度
                    detect()
                bunker_move_meter(connect_arm.__port_to_arm__, 2, 0.2, 0)
                with torch.no_grad():  # 一个上下文管理器，被该语句wrap起来的部分将不会track梯度
                    detect()
                bunker_move_meter(connect_arm.__port_to_arm__, 3, -0.2, 0)
                connect_arm.ArmAllData["bunker"]["remote control"]["swc"] = "up"
        else:
            time.sleep(0.01)




    # bunker_move_meter(port, 5, 0.2, 0)
    # with torch.no_grad():  # 一个上下文管理器，被该语句wrap起来的部分将不会track梯度
    #     detect()
    #
    # bunker_move_meter(port, 0.2, -0.2, 0)
    # with torch.no_grad():  # 一个上下文管理器，被该语句wrap起来的部分将不会track梯度
    #     detect()
    #
    # bunker_move_meter(port, 0.4, 0.2, 0)
    # with torch.no_grad():  # 一个上下文管理器，被该语句wrap起来的部分将不会track梯度
    #     detect()
    #
    # bunker_move_meter(port, 3.8, 0.2, 0)
    # with torch.no_grad():  # 一个上下文管理器，被该语句wrap起来的部分将不会track梯度
    #     detect()
    #
    # bunker_move_meter(port, 0.2, -0.2, 0)
    # with torch.no_grad():  # 一个上下文管理器，被该语句wrap起来的部分将不会track梯度
    #     detect()
    #
    # bunker_move_meter(port, 0.4, 0.2, 0)
    # with torch.no_grad():  # 一个上下文管理器，被该语句wrap起来的部分将不会track梯度
    #     detect()
    #
    # bunker_move_meter(port, 9.2, -0.2, 0)
