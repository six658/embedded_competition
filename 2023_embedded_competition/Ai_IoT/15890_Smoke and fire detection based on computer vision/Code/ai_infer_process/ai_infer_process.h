

#ifndef AI_INFER_PROCESS_H
#define AI_INFER_PROCESS_H

#include <stdint.h>
#include "sample_comm_nnie.h"

#if __cplusplus
extern "C" {
#endif

#define HI_PER_BASE         100
#define HI_OVEN_BASE        2 // Even base

/*
 * 矩形框坐标定�?
 * Definition of rectangular box coordinates
 此处是作者的一个小创新，通过RectBox结构体增加cls、score可以很好地完成函数中的参数转换与函数实现
 */
typedef struct RectBox {
    int xmin;
    int xmax;
    int ymin;
    int ymax;
    int cls; // The category of the object, an integer> 0
    uint32_t score; // Object's credibility score
} RectBox;

/*
 * 识别的结果信�?
 * Recognized number information
 */
typedef struct RecogNumInfo {
    uint32_t num; // Recognized numeric value, 0~1
    uint32_t score; // The credibility score of a number, the value range of which is defined by a specific model
    
} RecogNumInfo;

/*
 * 与插件有关的信息
 * Plug related information
 */
typedef struct AiPlugLib {
    int width;
    int height;
    uintptr_t model;
} AiPlugLib;

/*
 * 检测�?�象信息
 * Information of detected objects
 */
typedef struct DetectObjInfo {
    int cls; // The category of the object, an integer> 0
    RectBox box; // The rectangular area of the object (pixels)
    float score; // Object's credibility score
} DetectObjInfo;

/*
 * 销毁CNN模型
 * Destroy CNN model
 */
void CnnDestroy(SAMPLE_SVP_NNIE_CFG_S *self);

/*
 * 基于模型文件创建CNN模型
 * Create CNN model based mode file
 */
int CnnCreate(SAMPLE_SVP_NNIE_CFG_S **model, const char* modelFile);

/*
 * 对一帧图像进行推�?
 * Calculate a frame of image
 */
int CnnCalImg(SAMPLE_SVP_NNIE_CFG_S* self,
    const IVE_IMAGE_S *img, RecogNumInfo resBuf[], int resSize, int* resLen);

/*
 * 函数：基于模型文件创建Yolov2模型
 * function : Creat Yolov2 model basad mode file
 */
int Yolo2Create(SAMPLE_SVP_NNIE_CFG_S **model, const char* modelFile);

/*
 * 销毁Yolov2模型
 * Destroy Yolov2 model
 */
void Yolo2Destory(SAMPLE_SVP_NNIE_CFG_S *self);

/*
 * 对一�?yuv图片进�?�推�?
 * Calculation yuv image
 */
int Yolo2CalImg(SAMPLE_SVP_NNIE_CFG_S* self,
    const IVE_IMAGE_S *img, DetectObjInfo resBuf[], int resSize, int* resLen);

#ifdef __cplusplus
}
#endif
#endif
