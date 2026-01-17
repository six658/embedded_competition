#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <sys/time.h>
#include <stdarg.h>

#include "yolov3_face_detector.h"
#include "sample_svp_nnie_software.h"
#include "sample_media_ai.h"
#include "vgs_img.h"
#include "hi_type.h"
#include "sample_comm_nnie.h"
#include "sample_comm_svp.h"
#include "nnie_face_detection_params.h"

/* 未使用的函数声明 */
#ifdef __GNUC__
#define UNUSED_FUNC __attribute__((unused))
#else
#define UNUSED_FUNC
#endif

/* ========== 内部静态变量 ========== */

/* YOLOv3人脸检测Anchor参数（适合人脸检测） */
static const HI_FLOAT g_faceAnchors[YOLOV3_SCALE_NUM][YOLOV3_ANCHOR_NUM * 2] = {
    // 大尺度Anchor - 检测大人脸 (适合远距离拍摄)
    {81.0f, 82.0f, 135.0f, 169.0f, 344.0f, 319.0f},
    // 中尺度Anchor - 检测中等人脸 (适合中距离拍摄)  
    {23.0f, 27.0f, 37.0f, 58.0f, 81.0f, 82.0f},
    // 小尺度Anchor - 检测小人脸 (适合近距离拍摄)
    {6.0f, 7.0f, 12.0f, 16.0f, 19.0f, 36.0f}
};

/* YOLOv3特征图尺寸（416x416输入对应的特征图） */
static const HI_U32 g_gridSizes[YOLOV3_SCALE_NUM][2] = {
    {13, 13}, // 大尺度特征图
    {26, 26}, // 中尺度特征图
    {52, 52}  // 小尺度特征图
};

/* ========== 内部函数声明 ========== */
UNUSED_FUNC static HI_S32 YOLOv3_InitModel(YOLOv3FaceDetector* detector, const char* modelPath);
UNUSED_FUNC static HI_S32 YOLOv3_InitSoftwareParam(YOLOv3FaceDetector* detector);
UNUSED_FUNC static void YOLOv3_DeinitSoftwareParam(YOLOv3FaceDetector* detector);
UNUSED_FUNC static FaceDetectionErrorCode YOLOv3_ConvertResult(const SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S* softwareParam,
    FaceBox* faceBoxes, HI_U32* faceNum);

/* ========== 工具函数实现 ========== */

HI_U64 YOLOv3_GetTimestamp(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (HI_U64)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

void YOLOv3_LogMessage(const YOLOv3FaceDetector* detector, HI_U32 level, const char* format, ...)
{
    if (detector == NULL || level > detector->logLevel) {
        return;
    }
    
    const char* levelStr[] = {"", "[ERROR]", "[WARN]", "[INFO]", "[DEBUG]"};
    
    printf("[YOLOV3_FACE]%s ", levelStr[level]);
    
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
}

void YOLOv3_UpdateStats(YOLOv3FaceDetector* detector, HI_U32 inferenceTime, HI_U32 faceNum, HI_BOOL success)
{
    if (detector == NULL) {
        return;
    }
    
    FaceDetectionStats* stats = &detector->stats;
    
    stats->totalInferences++;
    if (success) {
        stats->successInferences++;
        stats->totalFacesDetected += faceNum;
    }
    
    // 更新推理时间统计
    if (inferenceTime > stats->maxInferenceTime) {
        stats->maxInferenceTime = inferenceTime;
    }
    
    if (inferenceTime < stats->minInferenceTime || stats->minInferenceTime == 0xFFFFFFFF) {
        stats->minInferenceTime = inferenceTime;
    }
    
    // 计算平均推理时间
    if (stats->totalInferences > 0) {
        HI_U64 totalTime = (HI_U64)stats->avgInferenceTime * (stats->totalInferences - 1) + inferenceTime;
        stats->avgInferenceTime = (HI_U32)(totalTime / stats->totalInferences);
    }
}

HI_FLOAT YOLOv3_CalculateIoU(const FaceBox* box1, const FaceBox* box2)
{
    if (box1 == NULL || box2 == NULL) {
        return 0.0f;
    }
    
    HI_U32 x1 = box1->x;
    HI_U32 y1 = box1->y;
    HI_U32 x2 = box1->x + box1->width;
    HI_U32 y2 = box1->y + box1->height;
    
    HI_U32 x3 = box2->x;
    HI_U32 y3 = box2->y;
    HI_U32 x4 = box2->x + box2->width;
    HI_U32 y4 = box2->y + box2->height;
    
    // 计算交集
    HI_U32 intersectX1 = (x1 > x3) ? x1 : x3;
    HI_U32 intersectY1 = (y1 > y3) ? y1 : y3;
    HI_U32 intersectX2 = (x2 < x4) ? x2 : x4;
    HI_U32 intersectY2 = (y2 < y4) ? y2 : y4;
    
    if (intersectX2 <= intersectX1 || intersectY2 <= intersectY1) {
        return 0.0f;
    }
    
    HI_U32 intersectArea = (intersectX2 - intersectX1) * (intersectY2 - intersectY1);
    HI_U32 area1 = box1->width * box1->height;
    HI_U32 area2 = box2->width * box2->height;
    HI_U32 unionArea = area1 + area2 - intersectArea;
    
    return (HI_FLOAT)intersectArea / (HI_FLOAT)unionArea;
}

HI_BOOL YOLOv3_ValidateFaceBox(FaceBox* face, HI_U32 imgWidth, HI_U32 imgHeight, const FaceDetectionConfig* config)
{
    if (face == NULL || config == NULL) {
        return HI_FALSE;
    }
    
    // 基本尺寸检查
    if (face->width < config->minSize || face->width > config->maxSize ||
        face->height < config->minSize || face->height > config->maxSize) {
        return HI_FALSE;
    }
    
    // 边界检查和修正
    if (face->x >= imgWidth || face->y >= imgHeight) {
        return HI_FALSE;
    }
    
    if (face->x + face->width > imgWidth) {
        face->width = imgWidth - face->x;
    }
    
    if (face->y + face->height > imgHeight) {
        face->height = imgHeight - face->y;
    }
    
    // 宽高比检查
    HI_FLOAT aspectRatio = (HI_FLOAT)face->width / (HI_FLOAT)face->height;
    if (aspectRatio < 0.5f || aspectRatio > 2.0f) {
        return HI_FALSE;
    }
    
    // 最小面积检查
    if (face->width * face->height < config->minSize * config->minSize) {
        return HI_FALSE;
    }
    
    return HI_TRUE;
}

/* ========== NMS实现 ========== */

FaceDetectionErrorCode YOLOv3_NonMaxSuppression(const FaceBox* faces, HI_U32 faceNum, HI_FLOAT nmsThresh,
                                                FaceBox* outputFaces, HI_U32* outputNum)
{
    if (faces == NULL || outputFaces == NULL || outputNum == NULL) {
        return FACE_DETECT_ERR_NULL_PTR;
    }
    
    if (faceNum == 0) {
        *outputNum = 0;
        return FACE_DETECT_SUCCESS;
    }
    
    // 创建临时数组进行排序（按置信度降序）
    FaceBox* sortedFaces = (FaceBox*)malloc(faceNum * sizeof(FaceBox));
    if (sortedFaces == NULL) {
        return FACE_DETECT_ERR_NO_MEMORY;
    }
    
    memcpy(sortedFaces, faces, faceNum * sizeof(FaceBox));
    
    // 简单的冒泡排序（按置信度降序）
    for (HI_U32 i = 0; i < faceNum - 1; i++) {
        for (HI_U32 j = 0; j < faceNum - 1 - i; j++) {
            if (sortedFaces[j].confidence < sortedFaces[j + 1].confidence) {
                FaceBox temp = sortedFaces[j];
                sortedFaces[j] = sortedFaces[j + 1];
                sortedFaces[j + 1] = temp;
            }
        }
    }
    
    // NMS处理
    HI_BOOL* suppressed = (HI_BOOL*)calloc(faceNum, sizeof(HI_BOOL));
    if (suppressed == NULL) {
        free(sortedFaces);
        return FACE_DETECT_ERR_NO_MEMORY;
    }
    
    HI_U32 keepCount = 0;
    
    for (HI_U32 i = 0; i < faceNum && keepCount < FACE_DETECT_MAX_NUM; i++) {
        if (suppressed[i]) {
            continue;
        }
        
        // 保留当前框
        outputFaces[keepCount++] = sortedFaces[i];
        
        // 抑制与当前框重叠度高的其他框
        for (HI_U32 j = i + 1; j < faceNum; j++) {
            if (suppressed[j]) {
                continue;
            }
            
            HI_FLOAT iou = YOLOv3_CalculateIoU(&sortedFaces[i], &sortedFaces[j]);
            if (iou > nmsThresh) {
                suppressed[j] = HI_TRUE;
            }
        }
    }
    
    *outputNum = keepCount;
    
    free(sortedFaces);
    free(suppressed);
    
    return FACE_DETECT_SUCCESS;
}

/* ========== 模型初始化 ========== */

UNUSED_FUNC static HI_S32 YOLOv3_InitModel(YOLOv3FaceDetector* detector, const char* modelPath)
{
    HI_S32 ret = HI_SUCCESS;
    SAMPLE_SVP_NNIE_CFG_S* pstCfg = NULL;
    
    pstCfg = (SAMPLE_SVP_NNIE_CFG_S*)malloc(sizeof(SAMPLE_SVP_NNIE_CFG_S));
    if (pstCfg == NULL) {
        YOLOv3_LogMessage(detector, 1, "Failed to allocate memory for NNIE config\n");
        return HI_FAILURE;
    }
    
    memset(pstCfg, 0, sizeof(SAMPLE_SVP_NNIE_CFG_S));
    detector->pstNnieCfg = pstCfg;
    
    // 安全地复制模型路径
    HI_CHAR* pszPic = (HI_CHAR*)malloc(256);
    if (pszPic == NULL) {
        return HI_FAILURE;
    }
    strncpy(pszPic, modelPath, 255);
    pszPic[255] = '\0';
    pstCfg->pszPic = pszPic;
    
    // 设置模型参数
    pstCfg->u32MaxInputNum = 1;
    pstCfg->u32MaxRoiNum = 0;
    pstCfg->aenNnieCoreId[0] = SVP_NNIE_ID_0;
    
    // 加载模型（使用全局模型结构）
    ret = SAMPLE_COMM_SVP_NNIE_LoadModel(modelPath, &detector->stModel);
    if (ret != HI_SUCCESS) {
        YOLOv3_LogMessage(detector, 1, "Failed to load model: %s\n", modelPath);
        free(pstCfg);
        detector->pstNnieCfg = NULL;
        return ret;
    }
    
    // 初始化参数（使用全局参数结构）
    detector->stNnieParam.pstModel = &detector->stModel.stModel;
    ret = SAMPLE_COMM_SVP_NNIE_ParamInit(pstCfg, &detector->stNnieParam);
    if (ret != HI_SUCCESS) {
        YOLOv3_LogMessage(detector, 1, "Failed to initialize NNIE parameters\n");
        SAMPLE_COMM_SVP_NNIE_UnloadModel(&detector->stModel);
        free(pstCfg);
        detector->pstNnieCfg = NULL;
        return ret;
    }
    
    YOLOv3_LogMessage(detector, 3, "Model loaded successfully: %s\n", modelPath);
    return HI_SUCCESS;
}

UNUSED_FUNC static HI_S32 YOLOv3_InitSoftwareParam(YOLOv3FaceDetector* detector)
{
    HI_S32 ret = HI_SUCCESS;
    SAMPLE_SVP_NNIE_PARAM_S* pstNnieParam = &detector->stNnieParam;
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S* pstSoftwareParam = &detector->stSoftwareParam;
    
    HI_U32 u32ClassNum = YOLOV3_CLASS_NUM + 1; // +1 for background
    HI_U32 u32TotalSize = 0;
    HI_U32 u32DstRoiSize = 0;
    HI_U32 u32DstScoreSize = 0;
    HI_U32 u32ClassRoiNumSize = 0;
    HI_U32 u32TmpBufTotalSize = 0;
    HI_U64 u64PhyAddr = 0;
    HI_U8* pu8VirAddr = NULL;
    
    // 设置基本参数
    pstSoftwareParam->u32OriImHeight = YOLOV3_MODEL_HEIGHT;
    pstSoftwareParam->u32OriImWidth = YOLOV3_MODEL_WIDTH;
    pstSoftwareParam->u32BboxNumEachGrid = YOLOV3_ANCHOR_NUM;
    pstSoftwareParam->u32ClassNum = YOLOV3_CLASS_NUM;
    
    // 设置网格尺寸
    for (HI_U32 i = 0; i < YOLOV3_SCALE_NUM; i++) {
        pstSoftwareParam->au32GridNumHeight[i] = g_gridSizes[i][0];
        pstSoftwareParam->au32GridNumWidth[i] = g_gridSizes[i][1];
    }
    
    // 设置阈值
    pstSoftwareParam->u32NmsThresh = (HI_U32)(detector->config.nmsThresh * SAMPLE_SVP_NNIE_QUANT_BASE);
    pstSoftwareParam->u32ConfThresh = (HI_U32)(detector->config.confThresh * SAMPLE_SVP_NNIE_QUANT_BASE);
    pstSoftwareParam->u32MaxRoiNum = detector->config.maxFaceNum;
    
    // 设置Anchor参数
    for (HI_U32 i = 0; i < YOLOV3_SCALE_NUM; i++) {
        for (HI_U32 j = 0; j < YOLOV3_ANCHOR_NUM * 2; j++) {
            pstSoftwareParam->af32Bias[i][j] = g_faceAnchors[i][j];
        }
    }
    
    // 计算内存需求
    u32TmpBufTotalSize = SAMPLE_SVP_NNIE_Yolov3_GetResultTmpBuf(pstNnieParam, pstSoftwareParam);
    if (u32TmpBufTotalSize == 0) {
        YOLOv3_LogMessage(detector, 1, "Failed to calculate temporary buffer size\n");
        return HI_FAILURE;
    }
    
    u32DstRoiSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftwareParam->u32MaxRoiNum * 
                                           sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
    u32DstScoreSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftwareParam->u32MaxRoiNum * sizeof(HI_U32));
    u32ClassRoiNumSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
    u32TotalSize = u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize + u32ClassRoiNumSize;
    
    // 分配内存
    ret = SAMPLE_COMM_SVP_MallocCached("YOLOV3_FACE", NULL, &u64PhyAddr, (void**)&pu8VirAddr, u32TotalSize);
    if (ret != HI_SUCCESS) {
        YOLOv3_LogMessage(detector, 1, "Failed to allocate memory for software parameters\n");
        return ret;
    }
    
    memset(pu8VirAddr, 0, u32TotalSize);
    SAMPLE_COMM_SVP_FlushCache(u64PhyAddr, (void*)pu8VirAddr, u32TotalSize);
    
    // 设置缓冲区地址
    pstSoftwareParam->stGetResultTmpBuf.u64PhyAddr = u64PhyAddr;
    pstSoftwareParam->stGetResultTmpBuf.u64VirAddr = (HI_U64)((HI_UINTPTR_T)pu8VirAddr);
    
    // 设置输出Blob
    pstSoftwareParam->stDstRoi.enType = SVP_BLOB_TYPE_S32;
    pstSoftwareParam->stDstRoi.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize;
    pstSoftwareParam->stDstRoi.u64VirAddr = (HI_U64)((HI_UINTPTR_T)(pu8VirAddr + u32TmpBufTotalSize));
    pstSoftwareParam->stDstRoi.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftwareParam->u32MaxRoiNum * 
                                                                  sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
    pstSoftwareParam->stDstRoi.u32Num = 1;
    pstSoftwareParam->stDstRoi.unShape.stWhc.u32Chn = 1;
    pstSoftwareParam->stDstRoi.unShape.stWhc.u32Height = 1;
    pstSoftwareParam->stDstRoi.unShape.stWhc.u32Width = u32ClassNum * pstSoftwareParam->u32MaxRoiNum * 
                                                        SAMPLE_SVP_NNIE_COORDI_NUM;
    
    pstSoftwareParam->stDstScore.enType = SVP_BLOB_TYPE_S32;
    pstSoftwareParam->stDstScore.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize;
    pstSoftwareParam->stDstScore.u64VirAddr = (HI_U64)((HI_UINTPTR_T)(pu8VirAddr + u32TmpBufTotalSize + u32DstRoiSize));
    pstSoftwareParam->stDstScore.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftwareParam->u32MaxRoiNum * 
                                                                    sizeof(HI_U32));
    pstSoftwareParam->stDstScore.u32Num = 1;
    pstSoftwareParam->stDstScore.unShape.stWhc.u32Chn = 1;
    pstSoftwareParam->stDstScore.unShape.stWhc.u32Height = 1;
    pstSoftwareParam->stDstScore.unShape.stWhc.u32Width = u32ClassNum * pstSoftwareParam->u32MaxRoiNum;
    
    pstSoftwareParam->stClassRoiNum.enType = SVP_BLOB_TYPE_S32;
    pstSoftwareParam->stClassRoiNum.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize;
    pstSoftwareParam->stClassRoiNum.u64VirAddr = (HI_U64)((HI_UINTPTR_T)(pu8VirAddr + u32TmpBufTotalSize + 
                                                                         u32DstRoiSize + u32DstScoreSize));
    pstSoftwareParam->stClassRoiNum.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
    pstSoftwareParam->stClassRoiNum.u32Num = 1;
    pstSoftwareParam->stClassRoiNum.unShape.stWhc.u32Chn = 1;
    pstSoftwareParam->stClassRoiNum.unShape.stWhc.u32Height = 1;
    pstSoftwareParam->stClassRoiNum.unShape.stWhc.u32Width = u32ClassNum;
    
    YOLOv3_LogMessage(detector, 3, "Software parameters initialized successfully\n");
    return HI_SUCCESS;
}

UNUSED_FUNC static void YOLOv3_DeinitSoftwareParam(YOLOv3FaceDetector* detector)
{
    if (detector == NULL) {
        return;
    }
    
    if (detector->pstNnieCfg != NULL) {
        if (detector->pstNnieCfg->pszPic != NULL) {
            free((void*)detector->pstNnieCfg->pszPic);
            detector->pstNnieCfg->pszPic = NULL;
        }
        free(detector->pstNnieCfg);
    }
    
    if (detector->stSoftwareParam.stGetResultTmpBuf.u64VirAddr != 0) {
        SAMPLE_COMM_SVP_UnMapCached(&detector->stSoftwareParam.stGetResultTmpBuf,
                                   (void*)(uintptr_t)detector->stSoftwareParam.stGetResultTmpBuf.u64VirAddr,
                                   detector->stSoftwareParam.stGetResultTmpBuf.u32Size);
        SAMPLE_COMM_SVP_FreeCached("YOLOV3_FACE", &detector->stSoftwareParam.stGetResultTmpBuf.u64PhyAddr);
    }
}

UNUSED_FUNC static FaceDetectionErrorCode YOLOv3_ConvertResult(const SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S* softwareParam,
    FaceBox* faceBoxes, HI_U32* faceNum)
{
    // Implementation of YOLOv3_ConvertResult function
    return FACE_DETECT_SUCCESS; // Placeholder return, actual implementation needed
} 