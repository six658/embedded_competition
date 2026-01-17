/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "yolov2_hand_detect.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "misc_util.h"
#include "hisignalling.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

//来源图片的长宽
#define HAND_FRM_WIDTH     640
#define HAND_FRM_HEIGHT    384
// 单个图片目标检测数上限
#define DETECT_OBJ_MAX     16
// 框的粗细
#define DRAW_RETC_THICK    4    

// wk模型绝对路径
#define MODEL_FILE_GESTURE    "/userdata/models/hand_classify/hand_gesture.wk" // darknet framework wk model
// 定义需要存储的数据长度
#define STORETIMES 30


// 从视频帧转化来的图片
static IVE_IMAGE_S img;
static DetectObjInfo objs[DETECT_OBJ_MAX] = {0};
// boxs存储缩放变换以后的坐标
static RectBox boxs[DETECT_OBJ_MAX] = {0};
static RectBox objBoxs[DETECT_OBJ_MAX] = {0};
static RectBox remainingBoxs[DETECT_OBJ_MAX] = {0}; 
// 图像转化为视频帧
static VIDEO_FRAME_INFO_S frmIn;
static VIDEO_FRAME_INFO_S frmDst;
int uartFd = 0;
// 存储100个数据
static int StoreIndex = 0;
static RectBox StoreBox[STORETIMES] = {0};

/*
 * 加载车辆检测模型
 * Load hand detect and classify model
 */
HI_S32 Yolo2HandDetectResnetClassifyLoad(uintptr_t* model)
{
    HI_S32 ret;

    // 加载Yolo网络
    ret = HandDetectInit(); 
    *model = ret < 0 ? 0 : 1;
    SAMPLE_PRT("Load car detection model success\n");

    /*
     * Uart串口初始化
     * Uart open init
     */
    uartFd = UartOpenInit();
    if (uartFd < 0) {
        printf("uart1 open failed\r\n");
    } else {
        printf("uart1 open successed\r\n");
    }
    return ret;
}

/*
 * 卸载模型
 */
HI_S32 Yolo2HandDetectResnetClassifyUnload(uintptr_t model)
{
    HandDetectExit(); // 去初始化车辆检测模型
    close(uartFd);
    SAMPLE_PRT("Unload hand detect claasify model success\n");

    return 0;
}

/*
 * 车辆识别信息
 * Hand gesture recognition info
 */
static void HandDetectFlag(int class, unsigned char* coord)
{
    HI_CHAR *classname = NULL;
    switch (class) {
        case 1:
            classname = "Green Light";
            UartSendRead(uartFd, Greenlight, NULL); // 绿灯
            break;
        case 2:
            classname = "Yellow Light";
            UartSendRead(uartFd, Yellowlight, NULL); // 黄灯
            break;
        case 3:
            classname = "Red Light";
            UartSendRead(uartFd, Redlight, NULL); // 红灯
            break;
        case 4:
            classname = "Traffic Light";
            UartSendRead(uartFd, Trafficlight, NULL); // 红绿灯
            break;
        case 5:
            classname = "Car";
            UartSendRead(uartFd, Car, NULL); // 轿车
            break;
        case 6:
            classname = "Traffic Sign";
            UartSendRead(uartFd, Trafficsign, NULL); // 交通标志
            break;
        case 7:
            classname = "Truck";
            UartSendRead(uartFd, Truck, NULL); // 卡车
            break;
        case 8:
            classname = "Bus";
            UartSendRead(uartFd, Bus, NULL); // 客车
            break;
        case 9:
            classname = "Pedestrian";
            UartSendRead(uartFd, Pedestrian, NULL); // 行人
            break;
        case 10:
            UartSendRead(uartFd, Coordinate, coord); // 发送坐标
            break;
        default:
            classname = "Invalid";
            UartSendRead(uartFd, InvalidType, NULL); // 无效值
            break;
    }
    SAMPLE_PRT("Car detect success\n");
}

/*
 * 推理
 */
// 传入参数：
// model：yolo2的NNIE模型指针，srcFrm源视频帧的结构体指针，dstFrm目的视频帧的结构体指针
HI_S32 Yolo2HandDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    HI_S32 resLen = 0;
    int objNum;
    int ret;
    int num = 0;

    // 视频帧转化为图像，用指向img的指针接收
    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "hand detect for YUV Frm to Img FAIL, ret=%#x\n", ret);

    // objs为存储检测结果信息的结构体数组，objnum为返回的检测结果数量
    objNum = HandDetectCal(&img, objs); 
    // 未检测到物体的情况
    if(objNum==0){
        HandDetectFlag(0, NULL);
    }
    else {
        for (int i = 0; i < objNum; i++) {
        // 存储检测结果的坐标
        RectBox *box = &objs[i].box;
        // 坐标放缩变换，对box中的坐标进行修改
        RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        // 打印结果
        printf("Class: %d, P: %.2f, LA(%d, %d), RB(%d, %d)\n", objs[i].cls, objs[i].score, box->xmin,
        box->ymin, box->xmax, box->ymax);
        // UART发送坐标
        unsigned char sent_data[9] = {objs[i].cls, ((box->xmin)&0x0000FFFF)>>8, ((box->xmin)&0x0000FFFF),
        ((box->ymin)&0x0000FFFF)>>8, ((box->ymin)&0x0000FFFF), ((box->xmax)&0x0000FFFF)>>8,
        ((box->xmax)&0x0000FFFF), ((box->ymax)&0x0000FFFF)>>8, ((box->ymax)&0x0000FFFF)};
        HandDetectFlag(10, sent_data);
        // 将变换后的结果存储在boxs中
        boxs[i] = *box;
        // 存储数据
        StoreBox[StoreIndex++] = *box;
        // 一次性打印数据
        if(StoreIndex==STORETIMES){
            for(int index = 0; index < STORETIMES; index++){
                int out_x_min = StoreBox[index].xmin;
                int out_y_min = StoreBox[index].ymin;
                int out_x_max = StoreBox[index].xmax;
                int out_y_max = StoreBox[index].ymax;
                printf("Frame %d, LA:(%d, %d), RB:(%d, %d)\n", index+1, out_x_min, out_y_min, out_x_max, out_y_max);
            }
            StoreIndex = 0;
        }
    }
    }

    //画出所有的框
    for (int j = 0; j < objNum; j++){
        remainingBoxs[num++] = boxs[j];
        // 将打框后的视频帧存储到dstFrm指针
        MppFrmDrawRects(dstFrm, remainingBoxs, objNum, RGB888_RED, DRAW_RETC_THICK);
    }
    return ret;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
