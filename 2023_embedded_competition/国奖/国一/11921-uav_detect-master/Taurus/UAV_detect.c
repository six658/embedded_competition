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
#include <termios.h>

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* End of #ifdef __cplusplus */
// extern char itoa(int _Val,char *_DstBuf,int _Radix);
#define HAND_FRM_WIDTH 640
#define HAND_FRM_HEIGHT 384
#define DETECT_OBJ_MAX 32
#define RET_NUM_MAX 4
    // Draw the width of the line
#define WIDTH_LIMIT 32
#define HEIGHT_LIMIT 32
// #define IMAGE_WIDTH        224  // The resolution of the model IMAGE sent to the classification is 224*224
// #define IMAGE_HEIGHT       224
#define DRAW_RETC_THICK 2
#define MODEL_FILE_GESTURE "/userdata/DJI_plus_YUV_inst.wk" // darknet framework wk model
#define YOLO_MIN(a, b) ((a) > (b) ? (b) : (a))
#define YOLO_MAX(a, b) ((a) < (b) ? (b) : (a))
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
    extern int num_distance;
    extern int threshold_distance;
    // typedef struct yolo_result
    // {
    // 	float left_up_x;

    // 	float left_up_y;

    // 	float right_down_x;

    // 	float right_down_y;

    // 	int class_index;

    // 	float score;

    // 	struct yolo_result* next;
    // }yolo_result;

    /*
     * 加载手部检测和手势分类模型
     * Load hand detect and classify model
     */

    void yolo_result_sort(yolo_result *output_result)
    { // 目前用这个做排序

        yolo_result *comparable_node = NULL; // 右节点，挨个指向右边所有节点

        yolo_result *comparable_next_node = NULL;

        yolo_result *current_node = output_result; // 左节点，其与右边每个节点做比较

        yolo_result *current_next_node = NULL;

        yolo_result temp_node = {0};

        while (current_node != NULL)
        {

            comparable_node = current_node->next;

            current_next_node = current_node->next; // 记录后续节点，方便调换数据后维持链表完整

            while (comparable_node != NULL)
            {

                comparable_next_node = comparable_node->next; // 记录后续节点，方便调换数据后维持链表完整

                if (current_node->score >= comparable_node->score)
                { // 如果大于它，说明后面的比它小，比较下一个

                    comparable_node = comparable_node->next;
                }
                else
                {
                    // 当大于 current_confidence 时，数据做调换，内存不变，小的放后面去
                    memcpy(&temp_node, current_node, sizeof(yolo_result));

                    memcpy(current_node, comparable_node, sizeof(yolo_result));

                    memcpy(comparable_node, &temp_node, sizeof(yolo_result));

                    current_node->next = current_next_node; // 链表接好

                    comparable_node->next = comparable_next_node;

                    comparable_node = comparable_node->next; // 更新位置，因为当前节点已经小于current_node ，不必再做比较
                }
            }

            current_node = current_node->next;
        }
    }

    void yolo_nms(yolo_result *output_result, float iou_threshold)
    {

        yolo_result *comparable_node = NULL; // 右节点，挨个指向右边所有节点

        yolo_result *comparable_former_node = NULL;

        yolo_result *current_node = output_result; // 左节点，其与右边每个节点做比较

        yolo_result *temp_node = NULL;

        float overlap_left_x = 0.0f;

        float overlap_left_y = 0.0f;

        float overlap_right_x = 0.0f;

        float overlap_right_y = 0.0f;

        float current_area = 0.0f, comparable_area = 0.0f, overlap_area = 0.0f;

        float nms_ratio = 0.0f;

        float overlap_w = 0.0f, overlap_h = 0.0f;

        //
        while (current_node != NULL)
        {

            comparable_node = current_node->next;

            comparable_former_node = current_node;
            // printf("current_node->score = %f\n", current_node->score);
            current_area = (current_node->right_down_x - current_node->left_up_x) * (current_node->right_down_y - current_node->left_up_y);

            while (comparable_node != NULL)
            {

                if (current_node->class_index != comparable_node->class_index)
                { // 如果类别不一致，没必要做 nms

                    comparable_former_node = comparable_node;

                    comparable_node = comparable_node->next;
                    continue;
                }
                // printf("comparable_node->score = %f\n", comparable_node->score);
                comparable_area = (comparable_node->right_down_x - comparable_node->left_up_x) * (comparable_node->right_down_y - comparable_node->left_up_y);

                overlap_left_x = YOLO_MAX(current_node->left_up_x, comparable_node->left_up_x);
                overlap_left_y = YOLO_MAX(current_node->left_up_y, comparable_node->left_up_y);

                overlap_right_x = YOLO_MIN(current_node->right_down_x, comparable_node->right_down_x);
                overlap_right_y = YOLO_MIN(current_node->right_down_y, comparable_node->right_down_y);

                overlap_w = YOLO_MAX((overlap_right_x - overlap_left_x), 0.0F);
                overlap_h = YOLO_MAX((overlap_right_y - overlap_left_y), 0.0F);
                overlap_area = YOLO_MAX((overlap_w * overlap_h), 0.0f); // 重叠区域面积

                nms_ratio = overlap_area / (current_area + comparable_area - overlap_area);

                if (nms_ratio > iou_threshold)
                { // 重叠过大，去掉

                    temp_node = comparable_node;

                    comparable_node = comparable_node->next;

                    comparable_former_node->next = comparable_node; // 链表接好

                    free(temp_node);
                }
                else
                {

                    comparable_former_node = comparable_node;

                    comparable_node = comparable_node->next;
                }
            }
            // printf("loop end \n");
            current_node = current_node->next;
        }
    }

    void printf_result(yolo_result *temp)
    {
        // printf("--------------------\n");

        while (temp != NULL)
        {

            printf("output_result->left_up_x = %f\t", temp->left_up_x);
            printf("output_result->left_up_y = %f\n", temp->left_up_y);

            printf("output_result->right_down_x = %f\t", temp->right_down_x);
            printf("output_result->right_down_y = %f\n", temp->right_down_y);

            printf("output_result->class_index = %d\t", temp->class_index);
            printf("output_result->score = %f\n\n", temp->score);

            temp = temp->next;
        }
        // printf("--------------------\n");
    }

    void release_result(yolo_result *output_result)
    {

        yolo_result *temp = NULL;

        while (output_result != NULL)
        {

            temp = output_result;

            output_result = output_result->next;

            free(temp);
        }
    }

    HI_S32 Yolo2HandDetectResnetClassifyLoad(uintptr_t *model)
    {
        SAMPLE_SVP_NNIE_CFG_S *self = NULL;
        HI_S32 ret;

        ret = CnnCreate(&self, MODEL_FILE_GESTURE);
        SAMPLE_PRT("RET=%u\n", ret);
        *model = ret < 0 ? 0 : (uintptr_t)self; // 首先判断ret < 0是否成立，若成立则返回":"前边的项0
        // HandDetectInit(); // Initialize the hand detection model
        SAMPLE_PRT("Load hand detect claasify model success\n");
        /*
         * Uart串口初始化
         * Uart open init
         */
        uartFd = UartOpenInit();
        if (uartFd < 0)
        {
            printf("uart1 open failed\r\n");
        }
        else
        {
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
        CnnDestroy((SAMPLE_SVP_NNIE_CFG_S *)model);
        // HandDetectExit(); // Uninitialize the hand detection model
        close(uartFd);
        SAMPLE_PRT("Unload hand detect claasify model success\n");

        return 0;
    }

    /*
     * 获得最大的手
     * Get the maximum hand
     */
    // static HI_S32 GetBiggestHandIndex(RectBox boxs[], int detectNum)
    // {
    //     HI_S32 handIndex = 0;
    //     HI_S32 biggestBoxIndex = handIndex;
    //     HI_S32 biggestBoxWidth = boxs[handIndex].xmax - boxs[handIndex].xmin + 1;
    //     HI_S32 biggestBoxHeight = boxs[handIndex].ymax - boxs[handIndex].ymin + 1;
    //     HI_S32 biggestBoxArea = biggestBoxWidth * biggestBoxHeight;

    //     for (handIndex = 1; handIndex < detectNum; handIndex++) {
    //         HI_S32 boxWidth = boxs[handIndex].xmax - boxs[handIndex].xmin + 1;
    //         HI_S32 boxHeight = boxs[handIndex].ymax - boxs[handIndex].ymin + 1;
    //         HI_S32 boxArea = boxWidth * boxHeight;
    //         if (biggestBoxArea < boxArea) {
    //             biggestBoxArea = boxArea;
    //             biggestBoxIndex = handIndex;
    //         }
    //         biggestBoxWidth = boxs[biggestBoxIndex].xmax - boxs[biggestBoxIndex].xmin + 1;
    //         biggestBoxHeight = boxs[biggestBoxIndex].ymax - boxs[biggestBoxIndex].ymin + 1;
    //     }

    //     if ((biggestBoxWidth == 1) || (biggestBoxHeight == 1) || (detectNum == 0)) {
    //         biggestBoxIndex = -1;
    //     }

    //     return biggestBoxIndex;
    // }

    /*
     * 手势识别信息
     * Hand gesture recognition info
     */
    int UartRead_1(int fd, char *buf, int len, int timeoutMs)
    {
        int ret = 0;
        size_t rsum = 0;
        ret = 0;
        fd_set rset;
        struct timeval time;
        int timeout = timeoutMs;
        char *readBuf = buf;
        int readLen = len;

        while (rsum < readLen)
        {
            time.tv_sec = timeout / 1000;                         /* 1000:转换成秒 */
            time.tv_usec = (timeout - time.tv_sec * 1000) * 1000; /* 1000, 1000:转换为微秒 */
            FD_ZERO(&rset);
            FD_SET(fd, &rset);
            ret = select(fd + 1, &rset, NULL, NULL, &time); // 非阻塞式读取数据
            if (ret <= 0)
            {
                if (ret == 0)
                {
                    printf("time over!\r\n");
                    return -1;
                }
                if (ret == -1)
                {
                    printf("select error!\r\n");
                    continue; // 信号中断
                }
                return -1;
            }
            else
            {
                ret = read(fd, (char *)readBuf + rsum, readLen - rsum);
                if (ret < 0)
                {
                    printf("read data failed\r\n");
                    return ret;
                }
                else
                {
                    rsum += ret;
                }
            }
        }
        return rsum;
    }

    int UartSend_1(int fd, char *buf, int len)
    {
        int ret = 0;
        int count = 0;
        char *sendBuf = buf;
        int sendLen = len;

        tcflush(fd, TCIFLUSH);

        while (sendLen > 0)
        {
            ret = write(fd, (char *)sendBuf + count, sendLen);
            if (ret < 1)
            {
                printf("write data below 1 byte % d\r\n", ret);
                break;
            }
            count += ret;
            sendLen = sendLen - ret;
        }

        return count;
    }

    // ret = UartSend(uartFd, (unsigned char*)gestureName, strlen(gestureName));
    static void HandDetectFlag(int num)
    {
        int readLen = 0;
        unsigned char uartReadBuff[2048] = {0}; /* 读取buff大小为2048 */
        HI_CHAR *gestureName = NULL;
        switch (num)
        {
        case 0u:
            gestureName = "L";
            UartSend_1(uartFd, (unsigned char *)gestureName, strlen(gestureName)); // 拳头手势
            // unsigned int RecvLen = strlen(gestureName);
            //  readLen = UartRead_1(uartFd, uartReadBuff, RecvLen, 1000); /* 1000 :time out */
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 1u:
            gestureName = "R";
            UartSend_1(uartFd, (unsigned char *)gestureName, strlen(gestureName)); // 拳头手势
            // unsigned int RecvLen1 = strlen(gestureName);
            //  readLen = UartRead_1(uartFd, uartReadBuff, RecvLen1, 1000); /* 1000 :time out */
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 2u:
            gestureName = "U";
            UartSend_1(uartFd, (unsigned char *)gestureName, strlen(gestureName)); // 拳头手势
                                                                                   // unsigned int RecvLen2 = strlen(gestureName);
                                                                                   //  readLen = UartRead_1(uartFd, uartReadBuff, RecvLen2, 1000); /* 1000 :time out */
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 3u:
            gestureName = "D";
            UartSend_1(uartFd, (unsigned char *)gestureName, strlen(gestureName)); // 拳头手势
            // unsigned int RecvLen3 = strlen(gestureName);
            //  readLen = UartRead_1(uartFd, uartReadBuff, RecvLen3, 1000); /* 1000 :time out */
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 4u:
            gestureName = "P";
            UartSend_1(uartFd, (unsigned char *)gestureName, strlen(gestureName)); // 拳头手势
            // unsigned int RecvLen3 = strlen(gestureName);
            //  readLen = UartRead_1(uartFd, uartReadBuff, RecvLen3, 1000); /* 1000 :time out */
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 5u:
            gestureName = "stopp";
            UartSend_1(uartFd, (unsigned char *)gestureName, strlen(gestureName)); // 拳头手势
            // unsigned int RecvLen3 = strlen(gestureName);
            //  readLen = UartRead_1(uartFd, uartReadBuff, RecvLen3, 1000); /* 1000 :time out */
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 6u:
            gestureName = "A";
            UartSend_1(uartFd, (unsigned char *)gestureName, strlen(gestureName)); // 拳头手势
            // unsigned int RecvLen3 = strlen(gestureName);
            //  readLen = UartRead_1(uartFd, uartReadBuff, RecvLen3, 1000); /* 1000 :time out */
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 7u:
            gestureName = "S";
            UartSend_1(uartFd, (unsigned char *)gestureName, strlen(gestureName)); // 拳头手势
            // unsigned int RecvLen3 = strlen(gestureName);
            //  readLen = UartRead_1(uartFd, uartReadBuff, RecvLen3, 1000); /* 1000 :time out */
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        }
    }

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
HI_S32 Yolo2HandDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm, int num_1, char *uartRead_1, char *uartRead_2)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S *)model;
    HI_S32 resLen = 0;
    int objNum;
    int ret;
    float left_x = 160.0f;
    float up_y = 85.0f;
    float right_x = 220.0f;
    float down_y = 120.0f;
    // int num_2=0;
    float center_x = 0.0;
    float center_y = 0.0;
    float size = 0;
    // int size =0;
    int distance_int = 0;

    unsigned char uartReadBuff[6] = {0};
    unsigned char uartsend[6] = {0};
    unsigned char threshold_value[6] = {0};
    int readLen = 0;
    unsigned int RecvLen = strlen("write");
    unsigned char distance_char[4];

    yolo_result *output_result = NULL;

    HI_S32 s32Ret = HI_SUCCESS;
    ISP_DEHAZE_ATTR_S stDehazeAttr;
    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S *)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "hand detect for YUV Frm to Img FAIL, ret=%#x\n", ret);
    ret = YOLOV5CalImg(self, &img, &output_result);
    if (output_result != NULL)
    {
        yolo_result_sort(output_result); // 输出结果排序，方便下面的 nms 处理

        yolo_nms(output_result, 0.001f); // nms
    }

    // MppFrmDrawRects(dstFrm, output_result, 1, RGB888_RED, DRAW_RETC_THICK);
    readLen = UartRead_1(uartFd, uartReadBuff, RecvLen, 0); /* 1000 :time out */
    printf("num_1----------%d\n", num_1);

    if (readLen > 0)
    {
        printf("uartReadBuff read data:%s\n", uartReadBuff);
        if (strcmp(uartReadBuff, "dehaz") == 0)
        {
            strcpy(uartRead_1, uartReadBuff);
        }
        if (strcmp(uartReadBuff, "hazee") == 0)
        {
            strcpy(uartRead_1, uartReadBuff);
        }
        if (uartReadBuff[4] == 'Q')
        {
            strncpy(threshold_value, uartReadBuff, 4);
            threshold_distance = atoi(threshold_value);
        }
        if (strcmp(uartReadBuff, "shown") == 0)
        {
            strcpy(uartRead_2, uartReadBuff);
        }
        if (strcmp(uartReadBuff, "nshow") == 0)
        {
            strcpy(uartRead_2, uartReadBuff);
        }
        if (strcmp(uartReadBuff, "write") == 0)
        {
            strcpy(uartRead_2, uartReadBuff);
        }
        if (strcmp(uartReadBuff, "close") == 0)
        {
            strcpy(uartRead_2, uartReadBuff);
        }
        // uartRead == "write";
    }
    printf("threshold----------%d\n", threshold_distance);
    if (strcmp(uartRead_1, "dehaz") == 0)
    {
        printf("--------dehaze------\n");
        s32Ret = HI_MPI_ISP_GetDehazeAttr(0, &stDehazeAttr);
        if (s32Ret != HI_SUCCESS)
        {
            printf("HI_MPI_ISP_GetDehazeAttr failed\n");
        }

        stDehazeAttr.bEnable = HI_TRUE;         // 使用Dehaze功能
        stDehazeAttr.enOpType = OP_TYPE_AUTO;   // 操作模式，自动
        stDehazeAttr.stAuto.u8strength = 200;   // 定义去雾自动模式属性，默认128。
        stDehazeAttr.bUserLutEnable = HI_FALSE; // 用户自定义去雾曲线，关闭
        s32Ret = HI_MPI_ISP_SetDehazeAttr(0, &stDehazeAttr);
        if (s32Ret != HI_SUCCESS)
        {
            printf("HI_MPI_ISP_SetAERouteAttr\n");
        }
    }
    if (strcmp(uartRead_1, "hazee") == 0)
    {
        printf("--------haze------\n");
        s32Ret = HI_MPI_ISP_GetDehazeAttr(0, &stDehazeAttr);
        if (s32Ret != HI_SUCCESS)
        {
            printf("HI_MPI_ISP_GetDehazeAttr failed\n");
        }
        stDehazeAttr.bEnable = HI_FALSE; // 不使用Dehaze功能
        s32Ret = HI_MPI_ISP_SetDehazeAttr(0, &stDehazeAttr);
        if (s32Ret != HI_SUCCESS)
        {
            printf("HI_MPI_ISP_SetAERouteAttr\n");
        }
    }

    if (strcmp(uartRead_2, "shown") == 0)
    {
        MppFrmDrawRects(dstFrm, output_result, 1, RGB888_RED, DRAW_RETC_THICK);
    }
    if (strcmp(uartRead_2, "nshow") == 0)
    {
        // MppFrmDrawRects(dstFrm, output_result, 1, RGB888_RED, DRAW_RETC_THICK);
    }
    if (strcmp(uartRead_2, "write") == 0)
    {
        MppFrmDrawRects(dstFrm, output_result, 1, RGB888_RED, DRAW_RETC_THICK);
        // ret =HI_MPI_VENC_SendFrame(1,&dstFrm,0);
        // if (ret != HI_SUCCESS) {
        //     SAMPLE_PRT("Error(%#x),HI_MPI_VENC_SendFrame-----------failed!\n");
        // }
        while (output_result == NULL)
        {
            if (num_1 % 2 == 0)
            {
                // printf("num---sweep-------%d\n", num_1);
                unsigned char uartsend[] = "ZZZZSZ";
                ret = UartSend_1(uartFd, (unsigned char *)uartsend, 6);
                // printf("num======%d\n",strlen(uartsend));
                SAMPLE_PRT("----gesture name11----:%s\n", uartsend);
            }
            break;
        }
        while (output_result != NULL)
        {
            distance_int = (int)(output_result->right_down_x - output_result->left_up_x) * 5;
            sprintf(distance_char, "%04d", distance_int);
            center_x = (output_result->right_down_x + output_result->left_up_x) / 2;
            center_y = (output_result->right_down_y + output_result->left_up_y) / 2;
            strncpy(uartsend, distance_char, 4);
            // num_distance += 1;
            // if (distance_int >= threshold_distance)
            // {

            //     uartsend[4] = 'A';
            //     uartsend[5] = 'W';
            //     // etectFlag(6);
            // }
            // else
            // {
            //     uartsend[4] = 'Z';
            //     // uartsend[5] = 'W';
            // }
            // if (num_1 % 2 == 0)
            // {
            //     // SAMPLE_PRT("---distance_char----:%s\n", distance_char);
            //     if (center_x < left_x)
            //     {
            //         uartsend[5] = 'L';
            //     }
            //     else if (center_x > right_x)
            //     {
            //         uartsend[5] = 'R';
            //     }
            //     else
            //     {
            //         if (center_y < up_y)
            //         {
            //             uartsend[5] = 'U';
            //         }
            //         else if (center_y > down_y)
            //         {
            //             uartsend[5] = 'D';
            //         }
            //         else
            //         {
            //             uartsend[5] = 'P';
            //         }
            //     }
            // }
            // ret = UartSend_1(uartFd, (unsigned char *)uartsend, strlen(uartsend));
            // SAMPLE_PRT("----gesture name end ----:%s\n", uartsend);
            output_result = output_result->next;

            // if (num_distance != 0)
            // {
            //     num_distance = num_distance % 3;
            //     printf("num_distance----------%d\n", num_distance);
            // }
            // printf("num_distance----------------------=%d\n", num_distance);
            break;
        }
        // if (num_distance != 0)
        // {
        //     num_distance += 1;
        //     num_distance = num_distance % 3;
        //     printf("num_distance----------%d\n", num_distance);
        // }
        // printf("num_distance----------------------=%d\n", num_distance);
    }
    return ret;
}
