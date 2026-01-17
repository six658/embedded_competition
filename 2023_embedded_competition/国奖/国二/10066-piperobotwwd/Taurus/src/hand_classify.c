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
#include <sys/prctl.h>

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "yolov2_hand_detect.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "misc_util.h"
#include "hisignalling.h"
#include "posix_help.h"
#include "audio_aac_adp.h"
#include "base_interface.h"
#include "osd_img.h"
#include "cnn_trash_classify.h"

// #include "audio_test.h"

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
#define MODEL_FILE_GESTURE    "/userdata/mkkka/piperesnet813_inst.wk" // darknet framework wk model
#define TXT_BEGX            20
#define TXT_BEGY            20
#define ARGB1555_YELLOW2    0xFF00 // 1 11111 11111 00000

#define NORM_BUF_SIZE       256 // normal buf size
#define SCORE_MAX           4096 
#define AUDIO_SCORE        40 
#define UNKOWN_WASTE          5
#define PROCESSNOICE_Q 40    //Q:过程噪声，Q增大，动态响应变快，收敛稳定性变坏
#define PROCESSNOICE_R 20    //R:测量噪声，R增大，动态响应变慢，收敛稳定性变好  
#define MATCH_THRESH 90000
#define FRAME_LOST_THRESH 10
#define MAX_CRACK_NUM 64
#define AUDIO_FRAME        14       // Recognize once every 15 frames, can be configured by yourself
#define MULTIPLE_OF_EXPANSION 100   
#define BUFFER_SIZE           16    // buffer size



static OsdSet* g_osdsTrash = NULL;
static HI_S32 g_osd0Trash = -1;

static HI_BOOL g_bAudioProcessStopSignal = HI_FALSE;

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
static int g_num = 108;
static int g_count = 0;
static SkPair g_stmChn = {
    .in = -1,
    .out = -1
};

////////////////////////////////////////////////卡尔曼滤波//////////////////////////////////////////////////////////////////////////////////
typedef struct RectBox_Center{
    double x;
    double y;
}RectBox_Center;

typedef struct Kalman_predict{
    int is_null;            //is_null 0 代表为空   1 代表有值
    int is_update;          //is_update 0 代表没更新 1 代表更新
    int frame_lost;         //多少帧没检测到
    RectBox_Center predict_center;
    RectBox_Center last;
    RectBox_Center p_last;
}Kalman_predict;

typedef struct Kalman_head{
    int crack_num;
    Kalman_predict predict[DETECT_OBJ_MAX];
}Kalman_head;


Kalman_head km_head = {
    .crack_num = 0,
    .predict = {0}, // 将数组元素全部初始化为0
};
static int shm_id=-1;
typedef struct shm_struct{
    int num;
    long long dis[MAX_CRACK_NUM];
}shm_struct;
shm_struct* shm_start;


int Distance_Cal(double x1, double y1, double x2, double y2){
    int dis=(x1-x2)*(x1-x2)+(y1-y2)*(y1-y2);
    //SAMPLE_PRT("distance:%d\n",dis);
    return dis;
}


void Kalman_Init(Kalman_head *head){        //初始化
    head->crack_num=0;
    memset(head->predict, 0, DETECT_OBJ_MAX*sizeof(Kalman_predict));
    SAMPLE_PRT("Kalman_Init: finish\n");
}

void Kalman_Match(RectBox_Center *boxs_center, int objNum, Kalman_head *head,IVE_IMAGE_S *img,RectBox* boxs){      //匹配
    double min_distance=4852800;
    int distance=-1;
    int mid_match=-1;
    int ret=HI_FAILURE;
    unsigned char readbuff[16] = {0};
    // int64_t begTime;
    for(int i=0; i<objNum; i++){    //遍历检测到的物体
        for(int j=0; j<DETECT_OBJ_MAX; j++){    //遍历预测框进行匹配
            if(head->predict[j].is_null){       //预测数组不是无用数组（非空）
                if(0==head->predict[j].is_update){      //未被匹配
                    distance=Distance_Cal(boxs_center[i].x, boxs_center[i].y,head->predict[j].predict_center.x, head->predict[j].predict_center.y);
                    if(MATCH_THRESH>distance){  //距离判断
                        if(min_distance>distance){  //判断距离最小的值
                            min_distance=distance;
                            mid_match=j;
                        }
                    }
                }
            }
        }

        SAMPLE_PRT("for(int i=0; i<objNum; i++)  : finish\n");
        if(mid_match==-1){  //没被匹配上，是新的
        SAMPLE_PRT("if(mid_match==-1){  : finish\n");
            shm_start->num++;
            head->crack_num=shm_start->num;
            for(int k=0;k<DETECT_OBJ_MAX;k++){  //选择空的预测数组位置
                if(head->predict[k].is_null==0){    //数组位置为空，初始化
                    head->predict[k].frame_lost=0;
                    head->predict[k].is_null=1;
                    head->predict[k].is_update=1;
                    head->predict[k].predict_center.x=boxs_center[i].x;
                    head->predict[k].predict_center.y=boxs_center[i].y;
                    head->predict[k].last.x=boxs_center[i].x;
                    head->predict[k].last.y=boxs_center[i].y;
                    head->predict[k].p_last.x=boxs_center[i].x;
                    head->predict[k].p_last.y=boxs_center[i].y;
                    SAMPLE_PRT("head->predict[k].p_last\n");
                    break;
                }
            }
        }
        else{   //匹配上了，更新
        SAMPLE_PRT("head->predict[mid_match].frame_lost=0;\n");
            head->predict[mid_match].frame_lost=0;
            head->predict[mid_match].is_update=1;
            head->predict[mid_match].predict_center.x=boxs_center[i].x;
            head->predict[mid_match].predict_center.y=boxs_center[i].y;
        }
        min_distance=4852800;
        distance=-1;
        mid_match=-1;
        SAMPLE_PRT("min_distancemin_distancemin_distance=0;\n");
    }
    SAMPLE_PRT("Kalman_Match: finish\n");
}


void Kalman_Check(Kalman_head *head){       //维护
    for(int i=0;i<DETECT_OBJ_MAX;i++){
        if(0==head->predict[i].is_update){//没被匹配的说明丢失，丢失帧数+1
            head->predict[i].frame_lost++;
        }
    }
    for(int i=0;i<DETECT_OBJ_MAX;i++){
        if(head->predict[i].frame_lost>FRAME_LOST_THRESH){//丢失帧数超过阈值，该丢弃
            head->predict[i].is_null=0;
            head->predict[i].frame_lost=0;
            //SAMPLE_PRT("Kalman_Check: find a frame lost,empty it\n");
        }
    }
    //SAMPLE_PRT("Kalman_Check: finish\n");
}

void Kalman_Filter(VIDEO_FRAME_INFO_S *dstFrm,Kalman_head *head)     //预测
{
    double px_mid;
    double py_mid;
    double kgx;
    double kgy;
    double px_last;
    double py_last;
    double x_out;
    double y_out;
    RectBox box;
    for(int i=0;i<DETECT_OBJ_MAX;i++){
        if(1==head->predict[i].is_null){//非空，对xy进行预测
            px_last=head->predict[i].p_last.x;
            py_last=head->predict[i].p_last.y;

            px_mid=px_last+PROCESSNOICE_Q;
            py_mid=py_last+PROCESSNOICE_Q;

            kgx=px_mid/(px_mid+PROCESSNOICE_R);
            kgy=py_mid/(py_mid+PROCESSNOICE_R);

            x_out=head->predict[i].last.x+kgx*(head->predict[i].predict_center.x-head->predict[i].last.x);
            y_out=head->predict[i].last.y+kgy*(head->predict[i].predict_center.y-head->predict[i].last.y);

            head->predict[i].p_last.x=(1-kgx)*px_mid;
            head->predict[i].p_last.y=(1-kgy)*py_mid;

            head->predict[i].last.x=x_out;
            head->predict[i].last.y=y_out;

            head->predict[i].predict_center.x=x_out;
            head->predict[i].predict_center.y=y_out;
            
            head->predict[i].is_update=0;
            //SAMPLE_PRT("px_last:%f ,py_last:%f ,px_mid:%f ,py_mid:%f ,kgx:%f ,kgy:%f ,x_out:%f, y_out:%f\n",px_last,py_last,px_mid,py_mid,kgx,kgy,x_out,y_out);
            //SAMPLE_PRT("**********************predict.y:%f,last.y:%f,p_last_y:%f***********************\n",head->predict[i].predict_center.y,head->predict[i].last.y,head->predict[i].p_last.y);
            
            /*可视化*/
            //SAMPLE_PRT("predict:(%.0f,%.0f)\n",x_out,y_out);
            box.xmin=(int)x_out-25;
            box.xmax=(int)x_out+25;
            box.ymin=(int)y_out-25;
            box.ymax=(int)y_out+25;
            MppFrmDrawRects(dstFrm, &box, 1, RGB888_YELLOW, DRAW_RETC_THICK);
        }
    }
    //SAMPLE_PRT("Kalman_Filter: finish\n");
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

/*
 * 加载手部检测和手势分类模型
 * Load hand detect and classify model
 */
HI_S32 Yolo2HandDetectResnetClassifyLoad(uintptr_t* model, OsdSet* osds)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;
    

    ret = OsdLibInit();
    HI_ASSERT(ret == HI_SUCCESS);

    g_osdsTrash = osds;
    HI_ASSERT(g_osdsTrash);
    g_osd0Trash = OsdsCreateRgn(g_osdsTrash);
    HI_ASSERT(g_osd0Trash >= 0);


    ret = CnnCreate(&self, MODEL_FILE_GESTURE);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    HandDetectInit(); // Initialize the hand detection model
    SAMPLE_PRT("Load hand detect claasify model success\n");    
    
    
    // Kalman_Init(&km_head);
    /*
     * Uart串口初始化
     * Uart open init
     */
    uartFd = UartOpenInit();
    if (uartFd < 0) {
        printf("uart1 open failed\r\n");
    } else {
        printf("uart1 open successed uartFd is %d \r\n",uartFd);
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
    OsdsClear(g_osdsTrash);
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
int prewhatclass=-1;
static void HandDetectFlag(const RecogNumInfo resBuf, HI_CHAR* buf, HI_S32 size)
{
    HI_CHAR *gestureName = NULL;
    unsigned int ret = 0;
    // static  unsigned int forweard_flag[5]={0,0,0,0,0};
    // unsigned int resbuf_now[5]={0,1,2,3,4};
    HI_S32 offset = 0;
    HI_U32 i = 0;

    // struct timeval time_stamp_i;
    // double time_s_now[5]={0,0,0,0,0};
    // static double time_s_old[5]={0,0,0,0,0};
    // gettimeofday(&time_stamp_i,NULL);

    // for(int i=0;i<5;i++){
    //     if(resbuf_now[i]==resBuf.num){
    //         if(forweard_flag[i]==1){
    //             gettimeofday(&time_stamp_i,NULL);
    //             time_s_now[i] = time_stamp_i.tv_sec + 0.000001 * time_stamp_i.tv_usec;
    //             if((time_s_now[i]-time_s_old[i])<=10){
    //                 time_s_old[i]=time_s_now[i];
    //                 return;
    //             }else {
    //                 time_s_old[i]=time_s_now[i];
    //             }
    //         }else if(forweard_flag[i]==0){
    //             time_s_old[i]=time_s_now[i];
    //             forweard_flag[i]=1;
    //         }
    //     }
    // }
    offset += snprintf_s(buf + offset, size - offset, size - offset - 1, "AI enabled;defect type: ");
    uint32_t score = resBuf.score * HI_PER_BASE / SCORE_MAX;
    switch (resBuf.num) {
        case 0u:
            gestureName = "liefeng";
            prewhatclass=0;
            ret = UartSend(uartFd, (unsigned char*)gestureName, strlen(gestureName));
             if (ret < 0) {
              printf("write data failed\r\n");
              }
              else{
                printf("write data success\r\n");
              }
            SAMPLE_PRT("----Defect name----:%s\n", gestureName);
            break;
        case 1u:
            gestureName = "Cleanable items";
            prewhatclass=1;
            ret = UartSend(uartFd, "nisha", strlen(gestureName));
            if (ret < 0) {
              printf("write data failed\r\n");
            }
            else{
                printf("write data success\r\n");
              }
            SAMPLE_PRT("----Defect name----:%s\n", gestureName);
            break;
        case 2u:
        // if((prewhatclass==3))
        // {
            gestureName = "podong";
            ret = UartSend(uartFd, (unsigned char*)gestureName, strlen(gestureName));
            if (ret < 0) {
              printf("write data failed\r\n");
            }else{
                printf("write data success\r\n");
              }
            
            SAMPLE_PRT("----Defect name----:%s\n", gestureName);
            break;
 
        case 3u:
 
            gestureName = "Cleanable items";
            prewhatclass=3;
            ret = UartSend(uartFd, "moss", strlen(gestureName));
            if (ret < 0) {
              printf("write data failed\r\n");
            }else{
                printf("write data success\r\n");
              }
            SAMPLE_PRT("----Defect name----:%s\n", gestureName);
            break;
     
        case 4u:
            gestureName = "zhangai";
            prewhatclass=4;
            ret = UartSend(uartFd, (unsigned char*)gestureName, strlen(gestureName));
            if (ret < 0) {
              printf("write data failed\r\n");
            }else{
                printf("write data sucess\r\n");
              }
            SAMPLE_PRT("----Defect name----:%s\n", gestureName);
            break;


    }
    offset += snprintf_s(buf + offset, size - offset, size - offset - 1,
            "%s%s %u:%u%%", (i == 0 ? " " : ", "), gestureName, (int)resBuf.num, (int)score);
        HI_ASSERT(offset < size);
    SAMPLE_PRT("Defect Defect success\n");
}

void vvuart_send(int addsend)
{
    HI_CHAR *gestureName = NULL;
    unsigned int ret = 0;
    static  unsigned int forweard_flag[5]={0,0,0,0,0};
    unsigned int resbuf_now[5]={0,1,2,3,4};

    struct timeval time_stamp_i;
    double time_s_now[5]={0,0,0,0,0};
    static double time_s_old[5]={0,0,0,0,0};
    gettimeofday(&time_stamp_i,NULL);

    for(int i=0;i<5;i++){
        if(resbuf_now[i]==addsend){
            if(forweard_flag[i]==1){
                gettimeofday(&time_stamp_i,NULL);
                time_s_now[i] = time_stamp_i.tv_sec + 0.000001 * time_stamp_i.tv_usec;
                if((time_s_now[i]-time_s_old[i])<=5){
                    time_s_old[i]=time_s_now[i];
                    return;
                }else {
                    time_s_old[i]=time_s_now[i];
                }
            }else if(forweard_flag[i]==0){
                time_s_old[i]=time_s_now[i];
                forweard_flag[i]=1;
            }
        }
    }
    switch (addsend) {
        case 0u:
            gestureName = "liefeng";
            // prewhatclass=0;
            ret = UartSend(uartFd, (unsigned char*)gestureName, strlen(gestureName));
             if (ret < 0) {
              printf("write data failed\r\n");
              }
              else{
                printf("write data success\r\n");
              }
            // SAMPLE_PRT("----Defect name----:%s\n", gestureName);
            break;
        case 1u:
            gestureName = "nisha";
            // prewhatclass=1;
            ret = UartSend(uartFd, (unsigned char*)gestureName, strlen(gestureName));
            if (ret < 0) {
              printf("write data failed\r\n");
            }
            else{
                printf("write data success\r\n");
              }
            // SAMPLE_PRT("----Defect name----:%s\n", gestureName);
            break;
        case 2u:
        // if((prewhatclass==3))
        // {
            gestureName = "podong";
            ret = UartSend(uartFd, (unsigned char*)gestureName, strlen(gestureName));
            if (ret < 0) {
              printf("write data failed\r\n");
            }else{
                printf("write data success\r\n");
              }
            
            SAMPLE_PRT("----Defect name----:%s\n", gestureName);
            break;
 
        case 3u:
 
            gestureName = "moss";
    
            // ret = UartSend(uartFd, (unsigned char*)gestureName, strlen(gestureName));
            if (ret < 0) {
              printf("write data failed\r\n");
            }else{
                printf("write data success\r\n");
              }
            SAMPLE_PRT("----Defect name----:%s\n", gestureName);
            break;
     
        case 4u:
            gestureName = "zhangai";
    
            // ret = UartSend(uartFd, (unsigned char*)gestureName, strlen(gestureName));
            if (ret < 0) {
              printf("write data failed\r\n");
            }else{
                printf("write data sucess\r\n");
              }
            SAMPLE_PRT("----Defect name----:%s\n", gestureName);
            break;


    }


}
/*
 * 手部检测和手势分类推理
 * Hand detect and classify calculation
 */

HI_S32 Yolo2HandDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    HI_S32 resLen = 0;
    int objNum;
    int ret;
    int num = 0;
    static HI_CHAR prevOsd[NORM_BUF_SIZE] = "";
    HI_CHAR osdBuf[NORM_BUF_SIZE] = "";
    RecogNumInfo resBuf[RET_NUM_MAX] = {0};

    int64_t begTime2;
    static int64_t yuv2RgbCost2 = 0;
    int64_t begTime1;
    static int64_t yuv2RgbCost1 = 0;
    RectBox_Center boxs_center[DETECT_OBJ_MAX]={0};

    struct timeval time_stamp_iii;


    int64_t crop_time=0;
    int64_t frmimg_time=0;

    double canncal_time=0;
    static double times_old=0;


    int64_t handdet_TIME=0;
    int64_t osd_time=0;
    int64_t destory_time=0;

    static int64_t crop_timecost = 0;
    static int64_t frmimg_timecost = 0;
    static int64_t canncal_timcost = 0;
    static int64_t handdet_TIMEcost = 0;
    static int64_t osd_timecost = 0;
    static int64_t destory_timecost = 0;
    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "hand detect for YUV Frm to Img FAIL, ret=%#x\n", ret);

    objNum = HandDetectCal(&img, objs); // Send IMG to the detection net for reasoning
    for (int i = 0; i < objNum; i++) {
        cnnBoxs[i] = objs[i].box;
        RectBox *box = &objs[i].box;
        RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        SAMPLE_PRT("yolo2_out: {%d, %d, %d, %d}\n", box->xmin, box->ymin, box->xmax, box->ymax);
        boxs[i] = *box;
        boxs_center[i].x=(boxs[i].xmin+boxs[i].xmax)/2;
        boxs_center[i].y=(boxs[i].ymin+boxs[i].ymax)/2;
    }
    biggestBoxIndex = GetBiggestHandIndex(boxs, objNum);
    // SAMPLE_PRT("biggestBoxIndex:%d, objNum:%d\n", biggestBoxIndex, objNum);
    //卡尔曼滤波 匹配 维护 预测
    /*
     * 当检测到对象时，在DSTFRM中绘制一个矩形
     * When an object is detected, a rectangle is drawn in the DSTFRM
     */
    if (objNum >0) {
        MppFrmDrawRects(dstFrm, boxs, objNum, RGB888_RED, DRAW_RETC_THICK); // Target hand objnum is equal to 1
        // MppFrmDrawRects(dstFrm, objBoxs, 1, RGB888_GREEN, DRAW_RETC_THICK); // Target hand objnum is equal to 1

        // for (int j = 0;j < objNum;j++) {
             /*
         * 裁剪出来的图像通过预处理送分类网进行推理
         * The cropped image is preprocessed and sent to the classification network for inference
         */
        gettimeofday(&time_stamp_iii,NULL);
        canncal_time = time_stamp_iii.tv_sec + 0.000001 * time_stamp_iii.tv_usec;
        if((canncal_time-times_old)<=1){

        }else
        {
            times_old=canncal_time;
            ret = ImgYuvCrop(&img, &imgIn, &cnnBoxs[biggestBoxIndex]);
        SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "ImgYuvCrop FAIL, ret=%#x\n", ret);


        if ((imgIn.u32Width >= WIDTH_LIMIT) && (imgIn.u32Height >= HEIGHT_LIMIT)) {
            COMPRESS_MODE_E enCompressMode = srcFrm->stVFrame.enCompressMode;

            ret = OrigImgToFrm(&imgIn, &frmIn);

            frmIn.stVFrame.enCompressMode = enCompressMode;
            // SAMPLE_PRT("crop u32Width = %d, img.u32Height = %d\n", imgIn.u32Width, imgIn.u32Height);
            ret = MppFrmResize(&frmIn, &frmDst, IMAGE_WIDTH, IMAGE_HEIGHT);
            ret = FrmToOrigImg(&frmDst, &imgDst);

            ret = CnnCalImg(self,  &imgDst, numInfo, sizeof(numInfo) / sizeof((numInfo)[0]), &resLen);
            // SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "CnnCalImg FAIL, ret=%#x\n", ret);
            HI_ASSERT(resLen <= sizeof(numInfo) / sizeof(numInfo[0]));
 

            HandDetectFlag(numInfo[0],osdBuf, sizeof(osdBuf));
            // vvuart_send(prewhatclass);
      
             if (FdWriteMsg(g_stmChn.out, &resBuf[0], sizeof(RecogNumInfo)) != sizeof(RecogNumInfo)) {
            SAMPLE_PRT("FdWriteMsg FAIL\n");

        }


            if (strcmp(osdBuf, prevOsd) != 0) {
        HiStrxfrm(prevOsd, osdBuf, sizeof(prevOsd));
        HI_OSD_ATTR_S rgn;
        TxtRgnInit(&rgn, osdBuf, TXT_BEGX, TXT_BEGY, ARGB1555_YELLOW2); // font width and heigt use default 40
        OsdsSetRgn(g_osdsTrash, g_osd0Trash, &rgn);


         }

     
            MppFrmDestroy(&frmDst);
            IveImgDestroy(&imgIn);

      

        }
        }
        // ret = ImgYuvCrop(&img, &imgIn, &cnnBoxs[biggestBoxIndex]);
        // SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "ImgYuvCrop FAIL, ret=%#x\n", ret);


        // if ((imgIn.u32Width >= WIDTH_LIMIT) && (imgIn.u32Height >= HEIGHT_LIMIT)) {
        //     COMPRESS_MODE_E enCompressMode = srcFrm->stVFrame.enCompressMode;

        //     ret = OrigImgToFrm(&imgIn, &frmIn);

        //     frmIn.stVFrame.enCompressMode = enCompressMode;
        //     // SAMPLE_PRT("crop u32Width = %d, img.u32Height = %d\n", imgIn.u32Width, imgIn.u32Height);
        //     ret = MppFrmResize(&frmIn, &frmDst, IMAGE_WIDTH, IMAGE_HEIGHT);
        //     ret = FrmToOrigImg(&frmDst, &imgDst);

        //     ret = CnnCalImg(self,  &imgDst, numInfo, sizeof(numInfo) / sizeof((numInfo)[0]), &resLen);
        //     // SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "CnnCalImg FAIL, ret=%#x\n", ret);
        //     HI_ASSERT(resLen <= sizeof(numInfo) / sizeof(numInfo[0]));
 

        //     HandDetectFlag(numInfo[0],osdBuf, sizeof(osdBuf));
        //     vvuart_send(prewhatclass);
      
        //      if (FdWriteMsg(g_stmChn.out, &resBuf[0], sizeof(RecogNumInfo)) != sizeof(RecogNumInfo)) {
        //     SAMPLE_PRT("FdWriteMsg FAIL\n");

        // }


        //     if (strcmp(osdBuf, prevOsd) != 0) {
        // HiStrxfrm(prevOsd, osdBuf, sizeof(prevOsd));
        // HI_OSD_ATTR_S rgn;
        // TxtRgnInit(&rgn, osdBuf, TXT_BEGX, TXT_BEGY, ARGB1555_YELLOW2); // font width and heigt use default 40
        // OsdsSetRgn(g_osdsTrash, g_osd0Trash, &rgn);


        //  }

     
        //     MppFrmDestroy(&frmDst);
        //     IveImgDestroy(&imgIn);

      

        // }
      

       
    }

    return ret;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
