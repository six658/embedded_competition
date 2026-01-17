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

#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif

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
#include <time.h>  // 添加 time.h 头文件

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

/*
 * 手势识别信息
 * Hand gesture recognition info
 */
static void HandDetectFlag(const RecogNumInfo resBuf)
{
    HI_CHAR *gestureName = NULL;
    switch (resBuf.num) {
        case 0u:
            gestureName = "gesture fist";
            UartSendRead(uartFd, FistGesture); // 拳头手势
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 1u:
            gestureName = "gesture indexUp";
            UartSendRead(uartFd, ForefingerGesture); // 食指手势
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 2u:
            gestureName = "gesture OK";
            UartSendRead(uartFd, OkGesture); // OK手势
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 3u:
            gestureName = "gesture palm";
            UartSendRead(uartFd, PalmGesture); // 手掌手势
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 4u:
            gestureName = "gesture yes";
            UartSendRead(uartFd, YesGesture); // yes手势
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 5u:
            gestureName = "gesture pinchOpen";
            UartSendRead(uartFd, ForefingerAndThumbGesture); // 食指 + 大拇指
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 6u:
            gestureName = "gesture phoneCall";
            UartSendRead(uartFd, LittleFingerAndThumbGesture); // 大拇指 + 小拇指
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        default:
            gestureName = "gesture others";
            UartSendRead(uartFd, InvalidGesture); // 无效值
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
    }
    SAMPLE_PRT("hand gesture success\n");
}
char classnamee[9][20] = {
    {"Apple"},
    {"Banana"},
    {"Grapes"},
    {"Kiwi"},
    {"Mango"},
    {"Orange"},
    {"Pineapple"},
    {"Sugerapple"},
    {"Watermelon"},
};

/* 新增代码开始 */

// 目标跟踪结构体
typedef struct {
    RectBox box;            // 目标的边界框
    int cls;                // 目标类别
    int continuous_count;   // 连续检测次数
    time_t last_detected;   // 最后一次检测到的时间
    bool recorded;          // 是否已记录
} TrackedObject;

#define MAX_TRACKED_OBJECTS 20
#define CONTINUOUS_THRESHOLD 15  // 连续检测阈值

static TrackedObject tracked_objects[MAX_TRACKED_OBJECTS];
static int tracked_count = 0;

// 计算两个边界框的重叠面积
static float CalculateOverlap(const RectBox *box1, const RectBox *box2) {
    int left = MAX(box1->xmin, box2->xmin);
    int right = MIN(box1->xmax, box2->xmax);
    int top = MAX(box1->ymin, box2->ymin);
    int bottom = MIN(box1->ymax, box2->ymax);
    
    if (right < left || bottom < top) {
        return 0.0f;
    }
    
    int overlap_width = right - left + 1;
    int overlap_height = bottom - top + 1;
    return (float)(overlap_width * overlap_height);
}


// 定义线程参数结构
typedef struct {
    uint8_t* y_data;       // Y分量数据
    uint8_t* uv_data;       // UV分量数据
    size_t y_size;          // Y数据大小
    size_t uv_size;         // UV数据大小
    uint32_t width;         // 图像宽度
    uint32_t height;        // 图像高度
    uint32_t y_stride;      // Y行跨距
    uint32_t uv_stride;     // UV行跨距
} SaveYuvThreadParams;

// 保存YUV数据线程函数
void* SaveYuvThread(void* arg) {
    SaveYuvThreadParams* params = (SaveYuvThreadParams*)arg;
    
    // 生成唯一文件名
    static int file_counter = 0;
    char filename[128];
    
    snprintf(filename, sizeof(filename), "/sdcard/ScanPhotos/yuv_frame_%04d.yuv", file_counter++);
    
    if (remove(filename) == 0) {
        printf("成功删除文件: %s\n", filename);
    }
    
    FILE* fp = fopen(filename, "wb");
    if (!fp) {
        SAMPLE_PRT("SaveYuvThread: failed to open %s\n", filename);
        goto cleanup;
    }
    
    // 写入Y和UV分量
    fwrite(params->y_data, 1, params->y_size, fp);
    fwrite(params->uv_data, 1, params->uv_size, fp);
    
    // 记录信息（可选）
    SAMPLE_PRT("Saved YUV: %s (W:%u H:%u Y:%zu UV:%zu)\n", 
                filename, params->width, params->height, params->y_size, params->uv_size);
    
    fclose(fp);

cleanup:
    // 释放内存资源
    if (params->y_data) free(params->y_data);
    if (params->uv_data) free(params->uv_data);
    free(params);
    return NULL;
}

// 修改后的启动YUV保存线程的函数
static void TriggerSaveYuvThread(const IVE_IMAGE_S *frame) {
    // 1. 准备线程参数
    SaveYuvThreadParams* params = malloc(sizeof(SaveYuvThreadParams));
    memset(params, 0, sizeof(SaveYuvThreadParams));
    
    // 2. 填充参数 - 直接从视频帧信息获取
    params->width = frame->u32Width;
    params->height = frame->u32Height;
    params->y_stride = frame->au32Stride[0];
    params->uv_stride = frame->au32Stride[1];
    
    // 3. 计算Y/UV分量大小
    // Y分量大小 = 高度 * Y行跨距
    params->y_size = frame->u32Height * frame->au32Stride[0];
    // UV分量大小 = (高度/2) * UV行跨距
    params->uv_size = (frame->u32Height / 2) * frame->au32Stride[1];
    
    // 4. 拷贝Y数据
    params->y_data = malloc(params->y_size);
    if (params->y_data && frame->au64VirAddr[0]) {
        memcpy(params->y_data, (void*)frame->au64VirAddr[0], params->y_size);
    }
    
    // 5. 拷贝UV数据
    params->uv_data = malloc(params->uv_size);
    if (params->uv_data && frame->au64VirAddr[1]) {
        memcpy(params->uv_data, (void*)frame->au64VirAddr[1], params->uv_size);
    }
    
    // 6. 创建线程
    pthread_t tid;
    pthread_create(&tid, NULL, SaveYuvThread, params);
    pthread_detach(tid);  // 线程结束后自动回收资源
}


// 修改后的更新跟踪目标列表函数（使用 IVE_IMAGE_S）
static void UpdateTrackedObjects(DetectObjInfo *objs, int objNum, const IVE_IMAGE_S *current_frame) {
    // 临时标记数组，用于记录哪些新检测的目标已被匹配
    bool matched[objNum];
    for (int i = 0; i < objNum; i++) matched[i] = false;
    
    // 更新现有跟踪目标
    for (int i = 0; i < tracked_count; i++) {
        float max_overlap = 0;
        int match_idx = -1;
        
        // 寻找最佳匹配的新检测目标
        for (int j = 0; j < objNum; j++) {
            if (matched[j]) continue;
            
            float overlap = CalculateOverlap(&tracked_objects[i].box, &objs[j].box);
            if (overlap > max_overlap) {
                max_overlap = overlap;
                match_idx = j;
            }
        }
        
        // 如果找到匹配且重叠面积足够大
        if (match_idx != -1 && max_overlap > 100) { // 重叠面积阈值
            matched[match_idx] = true;
            tracked_objects[i].box = objs[match_idx].box;
            tracked_objects[i].cls = objs[match_idx].cls;
            tracked_objects[i].continuous_count++;
            tracked_objects[i].last_detected = time(NULL);
            
            // 检查是否达到连续检测阈值
            if (!tracked_objects[i].recorded && 
                tracked_objects[i].continuous_count >= CONTINUOUS_THRESHOLD) {
                tracked_objects[i].recorded = true;
                
                // 记录目标信息
                time_t now = time(NULL);
                char time_str[20];
                strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", localtime(&now));
                
                SAMPLE_PRT("Target recorded! Class: %s, Continuous detections: %d, Time: %s\n",
                          classnamee[tracked_objects[i].cls], 
                          tracked_objects[i].continuous_count,
                          time_str);
                
                // ===== 新增：保存类别到txt文件 =====
                char RECORD_FILE[128];
                snprintf(RECORD_FILE, sizeof(RECORD_FILE), "/sdcard/ScanClasses.txt");
                FILE *fp = fopen(RECORD_FILE, "a");  // 以追加模式打开文件
                if (fp != NULL) {
                    fprintf(fp, "[%s] Class: %s\n", time_str, classnamee[tracked_objects[i].cls]);
                    fclose(fp);
                } else {
                    perror("Failed to open record file");
                }
                // ===== 文件写入结束 =====
                          
                /* 新增：达到阈值时触发YUV保存 */
                TriggerSaveYuvThread(current_frame);
            }
        } else {
            // 未检测到目标，重置计数
            tracked_objects[i].continuous_count = 0;
        }
    }
    
    // 添加新检测到的目标 (保持不变)
    for (int j = 0; j < objNum; j++) {
        if (!matched[j]) {
            if (tracked_count < MAX_TRACKED_OBJECTS) {
                tracked_objects[tracked_count].box = objs[j].box;
                tracked_objects[tracked_count].cls = objs[j].cls;
                tracked_objects[tracked_count].continuous_count = 1;
                tracked_objects[tracked_count].last_detected = time(NULL);
                tracked_objects[tracked_count].recorded = false;
                tracked_count++;
            }
        }
    }

    // 定期清理旧的目标 (保持不变)
    static int cleanup_counter = 0;
    if (++cleanup_counter >= 30) { // 每30帧清理一次
        cleanup_counter = 0;
        time_t now = time(NULL);
        for (int i = 0; i < tracked_count; ) {
            if (now - tracked_objects[i].last_detected > 5) { // 超过5秒未检测到
                // 移除该目标（将最后一个元素移到当前位置）
                tracked_objects[i] = tracked_objects[tracked_count - 1];
                tracked_count--;
            } else {
                i++;
            }
        }
    }
}

/* 新增代码结束 */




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

    /* 修改点1：调用更新跟踪目标时传入当前图像 */
    UpdateTrackedObjects(objs, objNum, &img);

    // /*====== 添加YUV保存线程 ======*/
    // {
    //     // 1. 准备线程参数
    //     SaveYuvThreadParams* params = malloc(sizeof(SaveYuvThreadParams));
    //     memset(params, 0, sizeof(SaveYuvThreadParams));
        
    //     // 2. 填充参数
    //     params->width = img.u32Width;
    //     params->height = img.u32Height;
    //     params->y_stride = img.au32Stride[0];
    //     params->uv_stride = img.au32Stride[1];
        
    //     // 3. 计算Y/UV分量大小
    //     // Y分量大小 = 高度 * Y行跨距
    //     params->y_size = img.u32Height * img.au32Stride[0];
    //     // UV分量大小 = (高度/2) * UV行跨距
    //     params->uv_size = (img.u32Height / 2) * img.au32Stride[1];
        
    //     // 4. 拷贝Y数据
    //     params->y_data = malloc(params->y_size);
    //     if (params->y_data && img.au64VirAddr[0]) {
    //         memcpy(params->y_data, (void*)img.au64VirAddr[0], params->y_size);
    //     }
        
    //     // 5. 拷贝UV数据
    //     params->uv_data = malloc(params->uv_size);
    //     if (params->uv_data && img.au64VirAddr[1]) {
    //         memcpy(params->uv_data, (void*)img.au64VirAddr[1], params->uv_size);
    //     }
        
    //     // 6. 创建线程
    //     pthread_t tid;
    //     pthread_create(&tid, NULL, SaveYuvThread, params);
    //     pthread_detach(tid);  // 线程结束后自动回收资源

    // }
    // /*====== 保存代码结束 ======*/

    // /* 新增：更新跟踪目标 */
    // UpdateTrackedObjects(objs, objNum);

    for (int i = 0; i < objNum; i++) {
        cnnBoxs[i] = objs[i].box;
        RectBox *box = &objs[i].box;
        RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
            SAMPLE_PRT("yolo5_out: {%d, %d, %d, %d} cls:%s, score:%f \n", box->xmin, box->ymin, box->xmax, box->ymax, classnamee[objs[i].cls], objs[i].score);
        
        boxs[i] = *box;
    }
    biggestBoxIndex = GetBiggestHandIndex(boxs, objNum);
    SAMPLE_PRT("biggestBoxIndex:%d, objNum:%d\n", biggestBoxIndex, objNum);

    /*
     * 当检测到对象时，在DSTFRM中绘制一个矩形
     * When an object is detected, a rectangle is drawn in the DSTFRM
     */
    if (biggestBoxIndex >= 0) {
        objBoxs[0] = boxs[biggestBoxIndex];
        MppFrmDrawRects(dstFrm, objBoxs, 1, RGB888_GREEN,8); // Target hand objnum is equal to 1

        for (int j = 0; (j < objNum) && (objNum > 1); j++) {
            if (j != biggestBoxIndex) {
                remainingBoxs[num++] = boxs[j];
                /*
                 * 其他手objnum等于objnum -1
                 * Others hand objnum is equal to objnum -1
                 */
                MppFrmDrawRects(dstFrm, remainingBoxs, objNum - 1, RGB888_RED, 8);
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
