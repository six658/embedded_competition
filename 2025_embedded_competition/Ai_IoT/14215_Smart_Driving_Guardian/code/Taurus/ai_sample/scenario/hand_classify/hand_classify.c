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

/*
 * 该文件提供了基于yolov2的手部检测以及基于resnet18的手势识别，属于两个wk串行推理。
 * 该文件提供了手部检测和手势识别的模型加载、模型卸载、模型推理以及AI flag业务处理的API接口。
 * 若一帧图像中出现多个手，我们通过算法将最大手作为目标手送分类网进行推理，
 * 并将目标手标记为绿色，其他手标记为红色。
 *
 * This file provides hand detection based on yolov2 and gesture recognition based on resnet18,
 * which belongs to two wk serial inferences. This file provides API interfaces for model loading,
 * model unloading, model reasoning, and AI flag business processing for hand detection
 * and gesture recognition. If there are multiple hands in one frame of image,
 * we use the algorithm to use the largest hand as the target hand for inference,
 * and mark the target hand as green and the other hands as red.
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

#define HAND_FRM_WIDTH     640
#define HAND_FRM_HEIGHT    384
#define DETECT_OBJ_MAX     32
#define RET_NUM_MAX        4
#define DRAW_RETC_THICK    2    // Draw the width of the line
#define WIDTH_LIMIT        32
#define HEIGHT_LIMIT       32
#define IMAGE_WIDTH        224  // The resolution of the model IMAGE sent to the classification is 224*224
#define IMAGE_HEIGHT       224
#define MODEL_FILE_GESTURE    "/userdata/models/hand_classify/hand_gesture.wk" // darknet framework wk model  //支线1.1：这是在嵌入式设备的位置，不需要用到的模型

static int biggestBoxIndex;
static IVE_IMAGE_S img;
static DetectObjInfo objs[DETECT_OBJ_MAX] = {0};
static RectBox boxs[DETECT_OBJ_MAX] = {0};
static RectBox objBoxs[DETECT_OBJ_MAX] = {0};
static RectBox remainingBoxs[DETECT_OBJ_MAX] = {0};
static RectBox cnnBoxs[DETECT_OBJ_MAX] = {0}; // Store the results of the classification network
static RecogNumInfo numInfo[RET_NUM_MAX] = {0};
static IVE_IMAGE_S imgIn;
static IVE_IMAGE_S imgDst;
static VIDEO_FRAME_INFO_S frmIn;
static VIDEO_FRAME_INFO_S frmDst;
int uartFd = 0;


/*
 * 加载手部检测和手势分类模型
 * Load hand detect and classify model
 */
HI_S32 Yolo2HandDetectResnetClassifyLoad(uintptr_t* model)//主函数9
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;
    *model = 1;
    // ret = CnnCreate(&self, MODEL_FILE_GESTURE);  //不需要加载
    // *model = ret < 0 ? 0 : (uintptr_t)self;
    HandDetectInit(); // Initialize the hand detection model  //支线1.3---重点---这才是加载yolov5模型的入口
    SAMPLE_PRT("Load hand detect claasify model success\n");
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
 * 卸载手部检测和手势分类模型
 * Unload hand detect and classify model
 */
HI_S32 Yolo2HandDetectResnetClassifyUnload(uintptr_t model)
{
    CnnDestroy((SAMPLE_SVP_NNIE_CFG_S*)model);
    HandDetectExit(); // Uninitialize the hand detection model
    close(uartFd);
    SAMPLE_PRT("Unload hand detect claasify model success\n");

    return 0;
}

/*
 * 获得最大的手
 * Get the maximum hand
 */
static HI_S32 GetBiggestHandIndex(RectBox boxs[], int detectNum)
{
    HI_S32 handIndex = 0;
    HI_S32 biggestBoxIndex = handIndex;
    HI_S32 biggestBoxWidth = boxs[handIndex].xmax - boxs[handIndex].xmin + 1;
    HI_S32 biggestBoxHeight = boxs[handIndex].ymax - boxs[handIndex].ymin + 1;
    HI_S32 biggestBoxArea = biggestBoxWidth * biggestBoxHeight;

    for (handIndex = 1; handIndex < detectNum; handIndex++) {
        HI_S32 boxWidth = boxs[handIndex].xmax - boxs[handIndex].xmin + 1;
        HI_S32 boxHeight = boxs[handIndex].ymax - boxs[handIndex].ymin + 1;
        HI_S32 boxArea = boxWidth * boxHeight;
        if (biggestBoxArea < boxArea) {
            biggestBoxArea = boxArea;
            biggestBoxIndex = handIndex;
        }
        biggestBoxWidth = boxs[biggestBoxIndex].xmax - boxs[biggestBoxIndex].xmin + 1;
        biggestBoxHeight = boxs[biggestBoxIndex].ymax - boxs[biggestBoxIndex].ymin + 1;
    }

    if ((biggestBoxWidth == 1) || (biggestBoxHeight == 1) || (detectNum == 0)) {
        biggestBoxIndex = -1;
    }

    return biggestBoxIndex;
}

static int eye_state , yawn_state;

/*
 * 手势识别信息
 * Hand gesture recognition info
 */
static void HandDetectFlag(const RecogNumInfo resBuf) 
{
    HI_CHAR *gestureName = NULL;
    
    // Switch statement to handle different object classes
    switch (resBuf.num) {
        case 0u:
            gestureName = "yawn";         //打哈欠
            // Your handling logic for "pedestrian"
            //UartSend(uartFd, (unsigned char *)"yawn\r\n" , strlen("yawn\r\n")); // Send UART command for pedestrian
            SAMPLE_PRT("----Detected Object----: %s\n", gestureName);
            yawn_state ++;
            break;
        case 1u:
            gestureName = "close eyes";             //闭眼
            // Your handling logic for "person"
            //UartSend(uartFd, (unsigned char *)"close eyes\r\n" , strlen("close eyes\r\n")); // Send UART command for person
            SAMPLE_PRT("----Detected Object----: %s\n", gestureName);
            eye_state ++;
            break;
        case 2u:
            gestureName = "thumb";            //大拇指
            // Your handling logic for "bicycle"
            //UartSend(uartFd, (unsigned char *)"thumb\r\n" , strlen("thumb\r\n")); // Send UART command for bicycle
            UartSend(uartFd, (unsigned char *)"WINDOW_ON\r\n" , strlen("WINDOW_ON\r\n")); // 关闭窗户
            AudioTest(7 , -1);//播放打开车窗的语音
            SAMPLE_PRT("----Detected Object----: %s\n", gestureName);
            break;
        case 3u:
            gestureName = "phone";                //玩手机
            // Your handling logic for "car"
            //UartSend(uartFd, (unsigned char *)"phone\r\n" , strlen("phone\r\n")); // Send UART command for car
            AudioTest(3 , -1);//播放玩手机的语音
            SAMPLE_PRT("----Detected Object----: %s\n", gestureName);
            break;
        case 4u:
            gestureName = "smoke";                //抽烟
            // Your handling logic for "van"
            //UartSend(uartFd, (unsigned char *)"smoke\r\n" , strlen("smoke\r\n")); // Send UART command for van
            AudioTest(4 , -1);//播放抽烟提醒的语音
            SAMPLE_PRT("----Detected Object----: %s\n", gestureName);
            break;
        case 5u:
            gestureName = "gun";              //枪
            // Your handling logic for "truck"
            //UartSend(uartFd, (unsigned char *)"gun\r\n" , strlen("gun\r\n"));// Send UART command for truck
            UartSend(uartFd, (unsigned char *)"FAN_OFF\r\n" , strlen("FAN_OFF\r\n")); // 关闭空调
            AudioTest(10 , -1);//播放关闭空调的语音
            SAMPLE_PRT("----Detected Object----: %s\n", gestureName);
            break;
        case 6u:
            gestureName = "yes";           //yes
            // Your handling logic for "tricycle"
            //UartSend(uartFd, (unsigned char *)"yes\r\n" , strlen("yes\r\n")); // Send UART command for tricycle
            UartSend(uartFd, (unsigned char *)"FAN_ON\r\n" , strlen("FAN_ON\r\n")); // 打开空调
            AudioTest(9 , -1);//播放打开空调的语音
            SAMPLE_PRT("----Detected Object----: %s\n", gestureName);
            break;
        case 7u:
            gestureName = "fist";     //拳头
            // Your handling logic for "awning tricycle"
            UartSend(uartFd, (unsigned char *)"WINDOW_OFF\r\n" , strlen("WINDOW_OFF\r\n")); // 关闭窗户
            AudioTest(8 , -1);
            SAMPLE_PRT("----Detected Object----: %s\n", gestureName);
            break;
        case 8u:
            gestureName = "drinking";                //喝水
            // Your handling logic for "bus"
            //UartSend(uartFd, (unsigned char *)"drinking\r\n" , strlen("drinking\r\n"));  // Send UART command for bus
            AudioTest(5 , -1);//播放喝水的语音
            SAMPLE_PRT("----Detected Object----: %s\n", gestureName);
            break;
        case 9u:
            gestureName = "tired";              //疲劳
            // Your handling logic for "motor"
            //UartSend(uartFd, (unsigned char *)"tired\r\n" , strlen("tired\r\n"));  // Send UART command for motor
            AudioTest(6 , -1);//播放疲劳驾驶的语音
            SAMPLE_PRT("----Detected Object----: %s\n", gestureName);
            break;
        default:
            gestureName = "unknown";            //无法识别
            //UartSend(uartFd, (unsigned char *)"unknown\r\n" , strlen("unknown\r\n"));  // Send UART command for unknown object
            SAMPLE_PRT("----Detected Object----: %s\n", gestureName);
            break;
    }
    if(yawn_state >= 3) //记录是否长时间打哈欠
    {
        yawn_state = 0;
        AudioTest(2 , -1);//播放频繁打哈欠的语音
    }
    if(eye_state >= 2) //记录是否长时间闭眼
    {
        AudioTest(1 , -1);
        eye_state = 0;
    }
    SAMPLE_PRT("Object detection success\n");
}
char classnamee[10][20] = {
    {"tiredyawn"},
    {"close eyes"},
    {"thumb"},
    {"phone"},
    {"smoke"},
    {"gun"},
    {"yes"},
    {"fist"},
    {"drinking"},
    {"tired"},
};
/*
 * 手部检测和手势分类推理
 * Hand detect and classify calculation
 */
HI_S32 Yolo2HandDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)//2 //cnnmodel，rezeimg，img
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    HI_S32 resLen = 0;
    int objNum;
    int ret;
    int num = 0;

    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "hand detect for YUV Frm to Img FAIL, ret=%#x\n", ret);
    objNum = HandDetectCal(&img, objs); // Send IMG to the detection net for reasoning
    for (int i = 0; i < objNum; i++) {
        cnnBoxs[i] = objs[i].box;
        RectBox *box = &objs[i].box;
        RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
            SAMPLE_PRT("yolo5_out: {%d, %d, %d, %d} cls:%s, score:%f \n", box->xmin, box->ymin, box->xmax, box->ymax, classnamee[objs[i].cls], objs[i].score);
        boxs[i] = *box;
    }
    biggestBoxIndex = GetBiggestHandIndex(boxs, objNum);
    //SAMPLE_PRT("biggestBoxIndex:%d, objNum:%d\n", biggestBoxIndex, objNum);

    /*
     * 当检测到对象时，在DSTFRM中绘制一个矩形
     * When an object is detected, a rectangle is drawn in the DSTFRM
     */
    if (biggestBoxIndex >= 0) {
        // for (int j = 0; j < objNum; j++) 
        // {
        //     numInfo[0].num = objs[j].cls;  // 获取当前目标的类别信息
        //     HandDetectFlag(numInfo[0]);    // 调用 HandDetectFlag 函数
        // }
        objBoxs[0] = boxs[biggestBoxIndex];
        MppFrmDrawRects(dstFrm, objBoxs, 1, RGB888_GREEN,8); // Target hand objnum is equal to 1    绘制矩形框

        numInfo[0].num = objs[biggestBoxIndex].cls;  // 只用 num 字段
        HandDetectFlag(numInfo[0]);                  // 只传第一个元素

        for (int j = 0; (j < objNum) && (objNum > 1); j++) {
            if (j != biggestBoxIndex) {
                remainingBoxs[num++] = boxs[j];
                /*
                 * 其他手objnum等于objnum -1
                 * Others hand objnum is equal to objnum -1
                 */
                MppFrmDrawRects(dstFrm, remainingBoxs, objNum - 1, RGB888_RED, 8);  //绘制多个矩形框
            }
        }
    }
    free(objs);
    return 1;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
