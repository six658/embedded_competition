#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <math.h>
#include "hi_comm_svp.h"
#include "mpi_vo.h"
#include "sample_comm_nnie.h"
#include "sample_comm_svp.h"
#include "ai_infer_process.h"
#include "face_detection_impl.h"
#include "nnie_face_detection_params.h"

#include "face_attention_classify.h"
#include "sample_media_ai.h"
#include "base_interface.h"
#include "vgs_img.h"
#include "osd_img.h"
#include "ive_img.h"

/* Forward declarations */
static void ConvertOfficialYolov3ResultToFaceBox(SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam,
    FaceBox* faceBoxes, HI_U32* faceNum, HI_U32 imgWidth, HI_U32 imgHeight);

/* YOLOv3人脸检测全局变量 */
static SAMPLE_SVP_NNIE_MODEL_S g_stYolov3FaceModel = {0};
static SAMPLE_SVP_NNIE_PARAM_S g_stYolov3FaceNnieParam = {0};
static SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S g_stYolov3FaceSoftwareParam = {0};

/* 定义处理段索引 */
static SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S stProcSegIdx = {0};

/* YOLOv3人脸检测配置参数 */
#define IMPROVED_YOLO3_FACE_WIDTH     416
#define IMPROVED_YOLO3_FACE_HEIGHT    416  
#define IMPROVED_YOLO3_FACE_CONF_THRESH  0.25f  // 人脸检测置信度阈值
#define IMPROVED_YOLO3_FACE_NMS_THRESH   0.02f  // NMS阈值
#define FACE_CLASS_NUM                1        // 专门人脸识别模型只有1个类别

/*
 * YOLOv3人脸检测软件参数初始化（完全参考官方实现）
 * Initialize YOLOv3 face detection software parameters (fully based on official implementation)
 */
static HI_S32 ImprovedYolo3FaceSoftwareInit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    HI_U32 u32ClassNum = 0;
    HI_U32 u32TotalSize = 0;
    HI_U32 u32DstRoiSize = 0;
    HI_U32 u32DstScoreSize = 0;
    HI_U32 u32ClassRoiNumSize = 0;
    HI_U32 u32TmpBufTotalSize = 0;
    HI_U64 u64PhyAddr = 0;
    HI_U8 *pu8VirAddr = NULL;

    /* 人脸检测模型参数配置 */
    pstSoftwareParam->u32OriImHeight = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Height;
    pstSoftwareParam->u32OriImWidth = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Width;
    pstSoftwareParam->u32BboxNumEachGrid = 3;
    pstSoftwareParam->u32ClassNum = 1;  // 仅人脸一个类别
    
    /* 网格尺寸配置 - 根据416x416输入调整 */
    pstSoftwareParam->au32GridNumHeight[0] = 13;  // 416/32 = 13
    pstSoftwareParam->au32GridNumHeight[1] = 26;  // 416/16 = 26
    pstSoftwareParam->au32GridNumHeight[2] = 52;  // 416/8 = 52
    pstSoftwareParam->au32GridNumWidth[0] = 13;
    pstSoftwareParam->au32GridNumWidth[1] = 26;
    pstSoftwareParam->au32GridNumWidth[2] = 52;
    
    /* 使用合理的阈值参数 */
    pstSoftwareParam->u32NmsThresh = (HI_U32)(0.3f * SAMPLE_SVP_NNIE_QUANT_BASE);    // NMS阈值
    pstSoftwareParam->u32ConfThresh = (HI_U32)(0.5f * SAMPLE_SVP_NNIE_QUANT_BASE);   // 置信度阈值
    pstSoftwareParam->u32MaxRoiNum = 50;  // 最大检测框数量
    
    /* 使用人脸检测专用的Anchor参数 */
    // 大尺度Anchor (13x13网格) - 适用于大人脸
    pstSoftwareParam->af32Bias[0][0] = 81;
    pstSoftwareParam->af32Bias[0][1] = 82;
    pstSoftwareParam->af32Bias[0][2] = 135;
    pstSoftwareParam->af32Bias[0][3] = 169;
    pstSoftwareParam->af32Bias[0][4] = 344;
    pstSoftwareParam->af32Bias[0][5] = 319;
    
    // 中尺度Anchor (26x26网格) - 适用于中等人脸
    pstSoftwareParam->af32Bias[1][0] = 23;
    pstSoftwareParam->af32Bias[1][1] = 27;
    pstSoftwareParam->af32Bias[1][2] = 37;
    pstSoftwareParam->af32Bias[1][3] = 58;
    pstSoftwareParam->af32Bias[1][4] = 81;
    pstSoftwareParam->af32Bias[1][5] = 82;
    
    // 小尺度Anchor (52x52网格) - 适用于小人脸
    pstSoftwareParam->af32Bias[2][0] = 4;
    pstSoftwareParam->af32Bias[2][1] = 6;
    pstSoftwareParam->af32Bias[2][2] = 8;
    pstSoftwareParam->af32Bias[2][3] = 14;
    pstSoftwareParam->af32Bias[2][4] = 15;
    pstSoftwareParam->af32Bias[2][5] = 11;

    /* 内存分配 */
    u32ClassNum = pstSoftwareParam->u32ClassNum + 1;  // +1 for background class

    /* 获取临时缓冲区大小 */
    u32TmpBufTotalSize = SAMPLE_SVP_NNIE_Yolov3_GetResultTmpBuf(pstNnieParam, 
        &pstSoftwareParam);

    /* 分配临时缓冲区 */
    if (u32TmpBufTotalSize > 0) {
        s32Ret = SAMPLE_COMM_SVP_MallocCached("YOLOV3_INIT",
            NULL, &pstSoftwareParam->stGetResultTmpBuf.u64PhyAddr,
            (void**)&pstSoftwareParam->stGetResultTmpBuf.u64VirAddr,
            u32TmpBufTotalSize);
        if (HI_SUCCESS != s32Ret) {
            SAMPLE_SVP_TRACE_ERR("Malloc memory failed!\n");
            return s32Ret;
        }
        memset((void*)pstSoftwareParam->stGetResultTmpBuf.u64VirAddr, 0, u32TmpBufTotalSize);
    }
    
    u32DstRoiSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftwareParam->u32MaxRoiNum * 
        sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
    u32DstScoreSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftwareParam->u32MaxRoiNum * sizeof(HI_U32));
    u32ClassRoiNumSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
    u32TotalSize = u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize + u32ClassRoiNumSize;

    /* 设置各个缓冲区地址 */
    pstSoftwareParam->stGetResultTmpBuf.u64PhyAddr = u64PhyAddr;
    pstSoftwareParam->stGetResultTmpBuf.u64VirAddr = (HI_U64)((HI_UINTPTR_T)pu8VirAddr);

    /* 设置输出Blob（完全参考官方实现） */
    pstSoftwareParam->stDstRoi.enType = SVP_BLOB_TYPE_S32;
    pstSoftwareParam->stDstRoi.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize;
    pstSoftwareParam->stDstRoi.u64VirAddr = (HI_U64)((HI_UINTPTR_T)(pu8VirAddr + u32TmpBufTotalSize));
    pstSoftwareParam->stDstRoi.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * 
        pstSoftwareParam->u32MaxRoiNum * sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
    pstSoftwareParam->stDstRoi.u32Num = 1;
    pstSoftwareParam->stDstRoi.unShape.stWhc.u32Chn = 1;
    pstSoftwareParam->stDstRoi.unShape.stWhc.u32Height = 1;
    pstSoftwareParam->stDstRoi.unShape.stWhc.u32Width = u32ClassNum * pstSoftwareParam->u32MaxRoiNum * 
        SAMPLE_SVP_NNIE_COORDI_NUM;

    pstSoftwareParam->stDstScore.enType = SVP_BLOB_TYPE_S32;
    pstSoftwareParam->stDstScore.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize;
    pstSoftwareParam->stDstScore.u64VirAddr = (HI_U64)((HI_UINTPTR_T)(pu8VirAddr + u32TmpBufTotalSize + u32DstRoiSize));
    pstSoftwareParam->stDstScore.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * 
        pstSoftwareParam->u32MaxRoiNum * sizeof(HI_U32));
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

    SAMPLE_PRT("Face Recognition YOLOv3 software parameters initialized successfully\n");
    SAMPLE_PRT("  - Model Type: Dedicated Face Recognition Model\n");
    SAMPLE_PRT("  - Class Number: %u (Face Only)\n", pstSoftwareParam->u32ClassNum);
    SAMPLE_PRT("  - Input Size: %ux%u\n", pstSoftwareParam->u32OriImWidth, pstSoftwareParam->u32OriImHeight);
    SAMPLE_PRT("  - Confidence Threshold: %.2f\n", IMPROVED_YOLO3_FACE_CONF_THRESH);
    SAMPLE_PRT("  - NMS Threshold: %.2f\n", IMPROVED_YOLO3_FACE_NMS_THRESH);
    return s32Ret;
}

/*
 * YOLOv3人脸检测软件参数去初始化
 * Deinitialize YOLOv3 face detection software parameters
 */
static HI_S32 ImprovedYolo3FaceSoftwareDeinit(SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    
    SAMPLE_SVP_CHECK_EXPR_RET(pstSoftwareParam == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error: pstSoftwareParam can't be NULL!\n");
    
    if ((pstSoftwareParam->stGetResultTmpBuf.u64PhyAddr != 0) &&
        (pstSoftwareParam->stGetResultTmpBuf.u64VirAddr != 0)) {
        SAMPLE_SVP_MMZ_FREE(pstSoftwareParam->stGetResultTmpBuf.u64PhyAddr,
            pstSoftwareParam->stGetResultTmpBuf.u64VirAddr);
        pstSoftwareParam->stGetResultTmpBuf.u64PhyAddr = 0;
        pstSoftwareParam->stGetResultTmpBuf.u64VirAddr = 0;
        pstSoftwareParam->stDstRoi.u64PhyAddr = 0;
        pstSoftwareParam->stDstRoi.u64VirAddr = 0;
        pstSoftwareParam->stDstScore.u64PhyAddr = 0;
        pstSoftwareParam->stDstScore.u64VirAddr = 0;
        pstSoftwareParam->stClassRoiNum.u64PhyAddr = 0;
        pstSoftwareParam->stClassRoiNum.u64VirAddr = 0;
    }
    
    return s32Ret;
}

/*
 * YOLOv3人脸检测参数初始化
 * Initialize YOLOv3 face detection parameters
 */
static HI_S32 ImprovedYolo3FaceParamInit(SAMPLE_SVP_NNIE_CFG_S *pstCfg, SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    
    /* 硬件参数初始化 */
    s32Ret = SAMPLE_COMM_SVP_NNIE_ParamInit(pstCfg, pstNnieParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error: SAMPLE_COMM_SVP_NNIE_ParamInit failed!\n");

    /* 软件参数初始化 */
    s32Ret = ImprovedYolo3FaceSoftwareInit(pstNnieParam, pstSoftwareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error: ImprovedYolo3FaceSoftwareInit failed!\n");

    return s32Ret;
    
INIT_FAIL_0:
    SAMPLE_COMM_SVP_NNIE_ParamDeinit(pstNnieParam);
    ImprovedYolo3FaceSoftwareDeinit(pstSoftwareParam);
    return HI_FAILURE;
}

/*
 * YOLOv3人脸检测去初始化
 * Deinitialize YOLOv3 face detection
 */
static HI_S32 ImprovedYolo3FaceDeinit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam, SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel)
{
    HI_S32 s32Ret = HI_SUCCESS;
    
    /* 硬件参数去初始化 */
    if (pstNnieParam != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_ParamDeinit(pstNnieParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error: SAMPLE_COMM_SVP_NNIE_ParamDeinit failed!\n");
    }
    
    /* 软件参数去初始化 */
    if (pstSoftwareParam != NULL) {
        s32Ret = ImprovedYolo3FaceSoftwareDeinit(pstSoftwareParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error: ImprovedYolo3FaceSoftwareDeinit failed!\n");
    }
    
    /* 模型去初始化 */
    if (pstNnieModel != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_UnloadModel(pstNnieModel);
        SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error: SAMPLE_COMM_SVP_NNIE_UnloadModel failed!\n");
    }
    
    return s32Ret;
}

/*
 * 转换专门人脸识别模型检测结果到FaceBox格式
 * Convert dedicated face recognition model results to FaceBox format
 */
static void ConvertImprovedYolov3ResultToFaceBox(SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam,
    FaceBox* faceBoxes, HI_U32* faceNum, HI_U32 imgWidth, HI_U32 imgHeight)
{
    HI_U32 i, u32RoiNumBias = 0;
    HI_U32 u32ScoreBias, u32BboxBias;
    HI_FLOAT f32Score;
    HI_S32* ps32Score = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stDstScore.u64VirAddr);
    HI_S32* ps32Roi = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stDstRoi.u64VirAddr);
    HI_S32* ps32ClassRoiNum = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stClassRoiNum.u64VirAddr);
    HI_U32 u32ClassNum = pstSoftwareParam->stClassRoiNum.unShape.stWhc.u32Width;
    HI_U32 validCount = 0;
    
    *faceNum = 0;
    
    /* 计算缩放因子 */
    HI_FLOAT scaleX = (HI_FLOAT)imgWidth / (HI_FLOAT)pstSoftwareParam->u32OriImWidth;
    HI_FLOAT scaleY = (HI_FLOAT)imgHeight / (HI_FLOAT)pstSoftwareParam->u32OriImHeight;
    
    SAMPLE_PRT("=== ConvertImprovedYolov3ResultToFaceBox Debug Info ===\n");
    SAMPLE_PRT("ClassNum: %u, Image Size: %ux%u, Model Size: %ux%u\n", 
        u32ClassNum, imgWidth, imgHeight, pstSoftwareParam->u32OriImWidth, pstSoftwareParam->u32OriImHeight);
    SAMPLE_PRT("Scale factors: X=%.3f, Y=%.3f\n", scaleX, scaleY);
    
    /* === 新增：详细的模型输出调试信息 === */
    SAMPLE_PRT("=== 模型输出原始数据分析 ===\n");
    SAMPLE_PRT("置信度阈值: %u (%.3f)\n", pstSoftwareParam->u32ConfThresh, 
               (float)pstSoftwareParam->u32ConfThresh / SAMPLE_SVP_NNIE_QUANT_BASE);
    SAMPLE_PRT("NMS阈值: %u (%.3f)\n", pstSoftwareParam->u32NmsThresh,
               (float)pstSoftwareParam->u32NmsThresh / SAMPLE_SVP_NNIE_QUANT_BASE);
    
    /* 检查分数数据的分布 */
    SAMPLE_PRT("=== 分数数据分析 (前10个) ===\n");
    for (i = 0; i < 10 && i < 32; i++) {
        HI_S32 rawScore = ps32Score[i];
        HI_FLOAT normalizedScore = (HI_FLOAT)rawScore / SAMPLE_SVP_NNIE_QUANT_BASE;
        SAMPLE_PRT("Score[%u]: raw=%d, normalized=%.6f\n", i, rawScore, normalizedScore);
    }
    
    /* 检查不同分数值的分布 */
    HI_U32 scoreHistogram[10] = {0}; // 统计不同分数范围的数量
    HI_S32 minScore = ps32Score[0], maxScore = ps32Score[0];
    for (i = 0; i < 32; i++) {
        HI_S32 score = ps32Score[i];
        if (score < minScore) minScore = score;
        if (score > maxScore) maxScore = score;
        
        // 分数分布统计
        if (score == 4096) scoreHistogram[0]++;
        else if (score > 3000) scoreHistogram[1]++;
        else if (score > 2000) scoreHistogram[2]++;
        else if (score > 1000) scoreHistogram[3]++;
        else if (score > 500) scoreHistogram[4]++;
        else if (score > 100) scoreHistogram[5]++;
        else if (score > 0) scoreHistogram[6]++;
        else if (score == 0) scoreHistogram[7]++;
        else scoreHistogram[8]++; // 负数
    }
    
    SAMPLE_PRT("=== 分数统计信息 ===\n");
    SAMPLE_PRT("分数范围: %d ~ %d\n", minScore, maxScore);
    SAMPLE_PRT("分数分布: 4096=%u, >3000=%u, >2000=%u, >1000=%u, >500=%u, >100=%u, >0=%u, =0=%u, <0=%u\n",
               scoreHistogram[0], scoreHistogram[1], scoreHistogram[2], scoreHistogram[3],
               scoreHistogram[4], scoreHistogram[5], scoreHistogram[6], scoreHistogram[7], scoreHistogram[8]);

    /* === 原有的调试信息 === */
    SAMPLE_PRT("=== YOLOv3 ClassRoiNum Debug Info ===\n");
    SAMPLE_PRT("ClassRoiNum PhyAddr: 0x%llx\n", pstSoftwareParam->stClassRoiNum.u64PhyAddr);
    SAMPLE_PRT("ClassRoiNum VirAddr: 0x%llx\n", pstSoftwareParam->stClassRoiNum.u64VirAddr);
    SAMPLE_PRT("ClassRoiNum Stride: %u\n", pstSoftwareParam->stClassRoiNum.u32Stride);
    SAMPLE_PRT("ClassRoiNum Shape.Width: %u\n", pstSoftwareParam->stClassRoiNum.unShape.stWhc.u32Width);
    SAMPLE_PRT("ClassRoiNum Type: %d\n", pstSoftwareParam->stClassRoiNum.enType);
    
    /* 打印原始字节数据 */
    HI_U8* pu8ClassRoiNum = (HI_U8*)ps32ClassRoiNum;
    SAMPLE_PRT("Raw ClassRoiNum bytes (first 16): ");
    for (i = 0; i < 16; i++) {
        SAMPLE_PRT("%02x ", pu8ClassRoiNum[i]);
    }
    SAMPLE_PRT("\n");

    /* === Fixed YOLOv3 ClassRoiNum Parsing (1-based indexing) === */
    SAMPLE_PRT("=== Fixed YOLOv3 ClassRoiNum Parsing (1-based indexing) ===\n");
    
    /* 使用官方解析方式：跳过背景类，处理人脸类 */
    u32RoiNumBias += ps32ClassRoiNum[0];  // 跳过背景类
    HI_U32 u32FaceDetections = ps32ClassRoiNum[1];  // 人脸类检测数量
    SAMPLE_PRT("Face class detections (ClassRoiNum[1]): %u\n", u32FaceDetections);
    
    /* 验证检测数量 */
    if (u32FaceDetections > 50) {
        SAMPLE_PRT("警告: 检测数量异常 (%u), 限制为50\n", u32FaceDetections);
        u32FaceDetections = 50;
    }
    
    SAMPLE_PRT("Total valid detections: %u\n", u32FaceDetections);
    SAMPLE_PRT("================================================\n");
    
    /* 设置偏移量 */
    u32ScoreBias = u32RoiNumBias;
    u32BboxBias = u32RoiNumBias * SAMPLE_SVP_NNIE_COORDI_NUM;
    
    SAMPLE_PRT("YOLOv3 Face Result conversion: ClassNum=%u, scale=(%.3f,%.3f)\n", 
               u32ClassNum, scaleX, scaleY);
    
    /* 处理人脸类别 (类别1) - 按照官方Detection_PrintResult的方式 */
    for (i = 1; i < u32ClassNum; i++) {
        u32ScoreBias = u32RoiNumBias;
        u32BboxBias = u32RoiNumBias * SAMPLE_SVP_NNIE_COORDI_NUM;
        
        SAMPLE_PRT("Processing class %u: %d detections, ScoreBias=%u, BboxBias=%u\n", 
            i, ps32ClassRoiNum[i], u32ScoreBias, u32BboxBias);
        
        /* 处理当前类别的所有检测框 */
        for (HI_U32 j = 0; j < (HI_U32)ps32ClassRoiNum[i] && validCount < DETECT_OBJ_MAX; j++) {
            f32Score = (HI_FLOAT)ps32Score[u32ScoreBias + j] / SAMPLE_SVP_NNIE_QUANT_BASE;
            
            /* 获取边界框坐标 */
            HI_S32 s32XMin = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM];
            HI_S32 s32YMin = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + 1];
            HI_S32 s32XMax = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + 2];
            HI_S32 s32YMax = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + 3];
            
            SAMPLE_PRT("Box[%u]: score=%d(%.3f), bbox=(%d,%d,%d,%d), size=(%dx%d)\n",
                j, (HI_S32)(f32Score * SAMPLE_SVP_NNIE_QUANT_BASE), f32Score, 
                s32XMin, s32YMin, s32XMax, s32YMax, s32XMax - s32XMin, s32YMax - s32YMin);
            
            /* 降低置信度阈值便于调试 */
            if (f32Score >= 0.01f) {
                /* 边界框合理性检查 */
                if (s32XMax > s32XMin && s32YMax > s32YMin && 
                    s32XMin >= 0 && s32YMin >= 0) {
                    
                    /* 缩放到原始图像尺寸 */
                    HI_U32 scaledX = (HI_U32)(s32XMin * scaleX);
                    HI_U32 scaledY = (HI_U32)(s32YMin * scaleY);
                    HI_U32 scaledWidth = (HI_U32)((s32XMax - s32XMin) * scaleX);
                    HI_U32 scaledHeight = (HI_U32)((s32YMax - s32YMin) * scaleY);
                    
                    /* 边界检查 */
                    if (scaledX + scaledWidth > imgWidth) {
                        scaledWidth = imgWidth - scaledX;
                    }
                    if (scaledY + scaledHeight > imgHeight) {
                        scaledHeight = imgHeight - scaledY;
                    }
                    
                    /* 放宽尺寸限制便于调试 */
                    if (scaledWidth >= 5 && scaledHeight >= 5 && 
                        scaledWidth <= 800 && scaledHeight <= 800 &&
                        scaledX < imgWidth && scaledY < imgHeight) {
                        
                        faceBoxes[validCount].x = scaledX;
                        faceBoxes[validCount].y = scaledY;
                        faceBoxes[validCount].width = scaledWidth;
                        faceBoxes[validCount].height = scaledHeight;
                        faceBoxes[validCount].confidence = (HI_U32)(f32Score * 100);
                        
                        SAMPLE_PRT("Valid Face[%u]: (%u,%u,%u,%u) conf=%u%%\n", 
                            validCount, scaledX, scaledY, scaledWidth, scaledHeight, 
                            faceBoxes[validCount].confidence);
                        validCount++;
                    } else {
                        SAMPLE_PRT("Skip box[%u]: invalid size or position\n", j);
                    }
                } else {
                    SAMPLE_PRT("Skip box[%u]: invalid coordinates\n", j);
                }
            } else {
                SAMPLE_PRT("Skip box[%u]: low confidence %.3f\n", j, f32Score);
            }
        }
        u32RoiNumBias += ps32ClassRoiNum[i];
    }
    
    *faceNum = validCount;
    SAMPLE_PRT("=== Final Result: %u valid faces detected ===\n", validCount);
}

/*
 * 初始化改进版YOLO3人脸检测模型
 * Initialize improved YOLO3 face detection model
 */
HI_S32 FaceDetectInit(uintptr_t* model, const char* modelFile)
{
    SAMPLE_SVP_NNIE_CFG_S *pstNnieCfg = NULL;
    HI_S32 s32Ret;
    HI_U32 u32PicNum = 1;

    if (model == NULL || modelFile == NULL) {
        SAMPLE_PRT("Error: Input parameters cannot be NULL\n");
        return HI_FAILURE;
    }

    SAMPLE_PRT("Dedicated Face Recognition Model init start, model file: %s\n", modelFile);

    /* 分配配置结构体内存 */
    pstNnieCfg = (SAMPLE_SVP_NNIE_CFG_S*)malloc(sizeof(*pstNnieCfg));
    if (pstNnieCfg == NULL) {
        SAMPLE_PRT("Error: malloc SAMPLE_SVP_NNIE_CFG_S failed\n");
        return HI_FAILURE;
    }
    memset_s(pstNnieCfg, sizeof(*pstNnieCfg), 0x00, sizeof(*pstNnieCfg));

    /* 设置配置参数 */
    pstNnieCfg->pszPic = NULL;
    pstNnieCfg->u32MaxInputNum = u32PicNum;
    pstNnieCfg->u32MaxRoiNum = 0;
    pstNnieCfg->aenNnieCoreId[0] = SVP_NNIE_ID_0;

    /* 系统初始化检查 */
    s32Ret = SAMPLE_COMM_SVP_CheckSysInit();
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: System not initialized, ret=%#x\n", s32Ret);
        goto INIT_FAIL_0;
    }

    /* 加载专门人脸识别模型 */
    SAMPLE_SVP_TRACE_INFO("Loading dedicated face recognition model!\n");
    s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel((char*)modelFile, &g_stYolov3FaceModel);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: SAMPLE_COMM_SVP_NNIE_LoadModel failed, ret=%#x\n", s32Ret);
        goto INIT_FAIL_0;
    }

    /* 专门人脸识别模型参数初始化 */
    SAMPLE_SVP_TRACE_INFO("Face recognition model parameter initialization!\n");
    g_stYolov3FaceNnieParam.pstModel = &g_stYolov3FaceModel.stModel;
    
    s32Ret = ImprovedYolo3FaceParamInit(pstNnieCfg, &g_stYolov3FaceNnieParam, &g_stYolov3FaceSoftwareParam);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: ImprovedYolo3FaceParamInit failed, ret=%#x\n", s32Ret);
        goto INIT_FAIL_1;
    }

    *model = (uintptr_t)pstNnieCfg;
    SAMPLE_PRT("Dedicated Face Recognition Model init success\n");
    return HI_SUCCESS;

INIT_FAIL_1:
    SAMPLE_COMM_SVP_NNIE_UnloadModel(&g_stYolov3FaceModel);
INIT_FAIL_0:
    if (pstNnieCfg != NULL) {
        free(pstNnieCfg);
    }
    return HI_FAILURE;
}

/*
 * 去初始化改进版YOLO3人脸检测模型
 * Deinitialize improved YOLO3 face detection model
 */
HI_S32 FaceDetectDeinit(uintptr_t model)
{
    SAMPLE_SVP_NNIE_CFG_S *pstNnieCfg = (SAMPLE_SVP_NNIE_CFG_S*)model;

    if (pstNnieCfg == NULL) {
        SAMPLE_PRT("Error: Model is NULL\n");
        return HI_FAILURE;
    }

    SAMPLE_PRT("Dedicated Face Recognition Model deinit start\n");

    /* 去初始化 */
    ImprovedYolo3FaceDeinit(&g_stYolov3FaceNnieParam, &g_stYolov3FaceSoftwareParam, &g_stYolov3FaceModel);
    
    /* 清理全局状态 */
    memset_s(&g_stYolov3FaceNnieParam, sizeof(g_stYolov3FaceNnieParam), 0, sizeof(g_stYolov3FaceNnieParam));
    memset_s(&g_stYolov3FaceSoftwareParam, sizeof(g_stYolov3FaceSoftwareParam), 0, sizeof(g_stYolov3FaceSoftwareParam));
    memset_s(&g_stYolov3FaceModel, sizeof(g_stYolov3FaceModel), 0, sizeof(g_stYolov3FaceModel));
    
    /* 释放配置结构体 */
    free(pstNnieCfg);

    SAMPLE_PRT("Dedicated Face Recognition Model deinit success\n");
    return HI_SUCCESS;
}

/*
 * 转换FaceBox到RectBox格式用于绘制
 * Convert FaceBox to RectBox format for drawing
 */
static void ConvertFaceBoxToRectBox(const FaceBox* faceBoxes, HI_U32 faceNum, RectBox* rectBoxes)
{
    for (HI_U32 i = 0; i < faceNum; i++) {
        rectBoxes[i].xmin = faceBoxes[i].x;
        rectBoxes[i].ymin = faceBoxes[i].y;
        rectBoxes[i].xmax = faceBoxes[i].x + faceBoxes[i].width;
        rectBoxes[i].ymax = faceBoxes[i].y + faceBoxes[i].height;
    }
}

/*
 * 专门人脸识别模型推理
 * Dedicated face recognition model inference
 */
HI_S32 FaceDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S* srcFrm, 
    VIDEO_FRAME_INFO_S* dstFrm, FaceBox* faceBoxes, HI_U32* faceNum)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    IVE_IMAGE_S img;
    VIDEO_FRAME_INFO_S resizeFrm;
    HI_S32 s32Ret;
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = {0};
    SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S stProcSegIdx = {0};
    HI_BOOL bResizeFrmValid = HI_FALSE;

    if (self == NULL || srcFrm == NULL || faceBoxes == NULL || faceNum == NULL) {
        SAMPLE_PRT("Error: Input parameters cannot be NULL\n");
        return HI_FAILURE;
    }

    *faceNum = 0;

    SAMPLE_PRT("Starting dedicated face recognition on %ux%u frame\n", 
        srcFrm->stVFrame.u32Width, srcFrm->stVFrame.u32Height);

    /* 检查信号状态 */
    extern HI_BOOL g_bSignalReceived;
    if (g_bSignalReceived == HI_TRUE) {
        SAMPLE_PRT("Signal received, aborting face detection\n");
        return HI_FAILURE;
    }

    /* 将帧大小调整为YOLOv3输入尺寸 */
    s32Ret = MppFrmResize(srcFrm, &resizeFrm, IMPROVED_YOLO3_FACE_WIDTH, IMPROVED_YOLO3_FACE_HEIGHT);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: MppFrmResize failed, ret=%#x\n", s32Ret);
        return s32Ret;
    }
    bResizeFrmValid = HI_TRUE;

    /* 将帧转换为IVE图像 */
    s32Ret = FrmToOrigImg(&resizeFrm, &img);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: FrmToOrigImg failed, ret=%#x\n", s32Ret);
        goto CLEANUP_AND_EXIT;
    }

    /* 再次检查信号状态 */
    if (g_bSignalReceived == HI_TRUE) {
        SAMPLE_PRT("Signal received during processing, aborting\n");
        s32Ret = HI_FAILURE;
        goto CLEANUP_AND_EXIT;
    }

    /* 填充源数据 */
    stInputDataIdx.u32SegIdx = 0;
    stInputDataIdx.u32NodeIdx = 0;
    s32Ret = FillNnieByImg(self, &g_stYolov3FaceNnieParam, 0, 0, &img);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: FillNnieByImg failed, ret=%#x\n", s32Ret);
        goto CLEANUP_AND_EXIT;
    }

    SAMPLE_PRT("Face Recognition Model: Starting NNIE forward inference\n");

    /* NNIE前向推理 */
    stProcSegIdx.u32SegIdx = 0;
    s32Ret = SAMPLE_SVP_NNIE_Forward(&g_stYolov3FaceNnieParam,
        (SVP_SRC_BLOB_S*)&stInputDataIdx,
        (SVP_DST_BLOB_S*)&stProcSegIdx,
        &stProcSegIdx);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: SAMPLE_SVP_NNIE_Forward failed, ret=%#x\n", s32Ret);
        goto CLEANUP_AND_EXIT;
    }

    SAMPLE_PRT("Face Recognition Model: NNIE inference completed, starting post-processing\n");

    /* === 添加NNIE原始输出分析 === */
    SAMPLE_PRT("=== NNIE Raw Output Analysis ===\n");
    
    /* 分析输出blob的数量和结构 */
    HI_U32 u32DstNum = g_stYolov3FaceNnieParam.pstModel->astSeg[0].u16DstNum;
    SAMPLE_PRT("NNIE Output Blob Count: %d\n", u32DstNum);
    
    for (HI_U32 i = 0; i < u32DstNum; i++) {
        SVP_BLOB_S *pstBlob = &g_stYolov3FaceNnieParam.astSegData[0].astDst[i];
        SAMPLE_PRT("Output Blob[%d]:\n", i);
        SAMPLE_PRT("  - Type: %d\n", pstBlob->enType);
        SAMPLE_PRT("  - Shape: C=%d, H=%d, W=%d\n", 
            pstBlob->unShape.stWhc.u32Chn,
            pstBlob->unShape.stWhc.u32Height,
            pstBlob->unShape.stWhc.u32Width);
        SAMPLE_PRT("  - Stride: %d\n", pstBlob->u32Stride);
        SAMPLE_PRT("  - PhyAddr: 0x%llx\n", pstBlob->u64PhyAddr);
        SAMPLE_PRT("  - VirAddr: 0x%llx\n", pstBlob->u64VirAddr);
        
        /* 采样前32个数值 */
        if (pstBlob->enType == SVP_BLOB_TYPE_S32) {
            HI_S32 *ps32Data = (HI_S32 *)pstBlob->u64VirAddr;
            SAMPLE_PRT("  - First 32 S32 values: ");
            for (HI_U32 j = 0; j < 32 && j < (pstBlob->unShape.stWhc.u32Chn * pstBlob->unShape.stWhc.u32Height * pstBlob->unShape.stWhc.u32Width); j++) {
                SAMPLE_PRT("%d ", ps32Data[j]);
            }
            SAMPLE_PRT("\n");
        } else if (pstBlob->enType == SVP_BLOB_TYPE_U8) {
            HI_U8 *pu8Data = (HI_U8 *)pstBlob->u64VirAddr;
            SAMPLE_PRT("  - First 32 U8 values: ");
            for (HI_U32 j = 0; j < 32 && j < (pstBlob->unShape.stWhc.u32Chn * pstBlob->unShape.stWhc.u32Height * pstBlob->unShape.stWhc.u32Width); j++) {
                SAMPLE_PRT("%d ", pu8Data[j]);
            }
            SAMPLE_PRT("\n");
        }
    }
    
    SAMPLE_PRT("=== End of NNIE Raw Output Analysis ===\n");

    /* 使用官方YOLOv3后处理算法 */
    s32Ret = SAMPLE_SVP_NNIE_Yolov3_GetResult(&g_stYolov3FaceNnieParam, &g_stYolov3FaceSoftwareParam);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: SAMPLE_SVP_NNIE_Yolov3_GetResult failed, ret=%#x\n", s32Ret);
        goto CLEANUP_AND_EXIT;
    }

    SAMPLE_PRT("Face Recognition Model: Post-processing completed, converting results\n");

    /* 立即释放resizeFrm内存 */
    if (bResizeFrmValid) {
        MppFrmDestroy(&resizeFrm);
        bResizeFrmValid = HI_FALSE;
    }

    /* 转换检测结果到人脸边界框格式 */
    ConvertImprovedYolov3ResultToFaceBox(&g_stYolov3FaceSoftwareParam, faceBoxes, faceNum,
                                        srcFrm->stVFrame.u32Width, srcFrm->stVFrame.u32Height);

    /* 如果需要显示检测结果，在dstFrm上绘制边界框 */
    if (dstFrm != NULL && *faceNum > 0) {
        RectBox rectBoxes[DETECT_OBJ_MAX];
        ConvertFaceBoxToRectBox(faceBoxes, *faceNum, rectBoxes);
        
        /* 绘制前两个置信度最高的人脸框 */
        HI_U32 boxesToDraw = (*faceNum > 2) ? 2 : *faceNum;
        
        for (HI_U32 i = 0; i < boxesToDraw; i++) {
            HI_U32 color = (i == 0) ? RGB888_GREEN : RGB888_BLUE;
            
            SAMPLE_PRT("Drawing face detection box %u: (%u,%u,%u,%u) conf=%u%%\n", 
                i, faceBoxes[i].x, faceBoxes[i].y, faceBoxes[i].width, faceBoxes[i].height,
                faceBoxes[i].confidence);
            
            HI_S32 drawRet = MppFrmDrawRects(dstFrm, &rectBoxes[i], 1, color, DRAW_RETC_THICK);
            if (drawRet != HI_SUCCESS) {
                SAMPLE_PRT("Warning: Failed to draw face box %u, ret=%#x\n", i, drawRet);
            }
        }
    }

    SAMPLE_PRT("Dedicated Face Recognition Model completed - detected %u faces\n", *faceNum);
    return HI_SUCCESS;

CLEANUP_AND_EXIT:
    /* 统一的错误处理和资源清理 */
    if (bResizeFrmValid) {
        MppFrmDestroy(&resizeFrm);
        SAMPLE_PRT("Cleaned up resizeFrm in error path\n");
    }
    return s32Ret;
}

HI_S32 ImprovedYolo3FaceCalImg(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam,
    IVE_IMAGE_S *pstSrc, FaceBox* faceBoxes, HI_U32* faceNum, HI_U32 imgWidth, HI_U32 imgHeight)
{
    HI_S32 s32Ret = HI_SUCCESS;
    IVE_IMAGE_S stDst;
    HI_U32 u32Size;
    HI_U8 *pu8VirAddr = NULL;
    HI_U64 u64PhyAddr = 0;
    
    SAMPLE_SVP_TRACE_INFO("YOLOv3 Face inference start - input: %dx%d, type=%d\n", 
        pstSrc->u32Width, pstSrc->u32Height, pstSrc->enType);
    
    /* YUV转BGR格式转换 */
    SAMPLE_SVP_TRACE_INFO("YOLOv3 Face: Converting YUV format (type=%d) to BGR\n", pstSrc->enType);
    
    /* 分配BGR图像内存 */
    u32Size = pstSrc->u32Width * pstSrc->u32Height * 3;
    s32Ret = SAMPLE_COMM_SVP_MallocCached("YOLO3_BGR_Image", NULL, (HI_U64 *)&u64PhyAddr, (void **)&pu8VirAddr, u32Size);
    if (HI_SUCCESS != s32Ret) {
        SAMPLE_SVP_TRACE_ERR("Malloc BGR image memory failed!\n");
        return s32Ret;
    }
    
    /* 设置BGR目标图像 */
    stDst.enType = IVE_IMAGE_TYPE_U8C3_PLANAR;
    stDst.u32Width = pstSrc->u32Width;
    stDst.u32Height = pstSrc->u32Height;
    stDst.au32Stride[0] = pstSrc->u32Width;
    stDst.au32Stride[1] = pstSrc->u32Width;
    stDst.au32Stride[2] = pstSrc->u32Width;
    stDst.au64PhyAddr[0] = u64PhyAddr + pstSrc->u32Width * pstSrc->u32Height * 2;  // B通道
    stDst.au64PhyAddr[1] = u64PhyAddr + pstSrc->u32Width * pstSrc->u32Height * 1;  // G通道
    stDst.au64PhyAddr[2] = u64PhyAddr + pstSrc->u32Width * pstSrc->u32Height * 0;  // R通道
    stDst.au64VirAddr[0] = (HI_U64)pu8VirAddr + pstSrc->u32Width * pstSrc->u32Height * 2;  // B通道
    stDst.au64VirAddr[1] = (HI_U64)pu8VirAddr + pstSrc->u32Width * pstSrc->u32Height * 1;  // G通道
    stDst.au64VirAddr[2] = (HI_U64)pu8VirAddr + pstSrc->u32Width * pstSrc->u32Height * 0;  // R通道
    
    /* 执行YUV到BGR转换 */
    s32Ret = LocalFrmToRgbImg(pstSrc, &stDst);
    if (HI_SUCCESS != s32Ret) {
        SAMPLE_SVP_TRACE_ERR("YUV to BGR conversion failed!\n");
        goto BGR_CLEANUP;
    }
    
    SAMPLE_SVP_TRACE_INFO("YOLOv3 Face: YUV to BGR conversion completed successfully\n");
    
    /* 设置NNIE输入数据 */
    pstNnieParam->astSegData[0].astSrc[0].enType = SVP_BLOB_TYPE_U8;
    pstNnieParam->astSegData[0].astSrc[0].u64PhyAddr = stDst.au64PhyAddr[0];
    pstNnieParam->astSegData[0].astSrc[0].u64VirAddr = stDst.au64VirAddr[0];
    pstNnieParam->astSegData[0].astSrc[0].u32Stride = stDst.au32Stride[0];
    pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Chn = 3;
    pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Height = stDst.u32Height;
    pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Width = stDst.u32Width;
    
    /* 执行NNIE前向推理 */
    SAMPLE_SVP_TRACE_INFO("YOLOv3 Face: Starting NNIE forward inference\n");
    s32Ret = SAMPLE_SVP_NNIE_Forward(&g_stYolov3FaceNnieParam,
        pstNnieParam->astSegData[0].astSrc,
        pstNnieParam->astSegData[0].astDst,
        &stProcSegIdx);
    if (HI_SUCCESS != s32Ret) {
        SAMPLE_SVP_TRACE_ERR("NNIE forward inference failed!\n");
        goto BGR_CLEANUP;
    }
    
    SAMPLE_SVP_TRACE_INFO("YOLOv3 Face: NNIE forward inference completed successfully\n");
    
    /* === 添加NNIE原始输出分析 === */
    SAMPLE_SVP_TRACE_INFO("=== NNIE Raw Output Analysis ===\n");
    
    /* 分析输出blob的数量和结构 */
    HI_U32 u32DstNum = pstNnieParam->pstModel->astSeg[0].u16DstNum;
    SAMPLE_SVP_TRACE_INFO("NNIE Output Blob Count: %d\n", u32DstNum);
    
    for (HI_U32 i = 0; i < u32DstNum; i++) {
        SVP_BLOB_S *pstBlob = &pstNnieParam->astSegData[0].astDst[i];
        SAMPLE_SVP_TRACE_INFO("Output Blob[%d]:\n", i);
        SAMPLE_SVP_TRACE_INFO("  - Type: %d\n", pstBlob->enType);
        SAMPLE_SVP_TRACE_INFO("  - Shape: C=%d, H=%d, W=%d\n", 
            pstBlob->unShape.stWhc.u32Chn,
            pstBlob->unShape.stWhc.u32Height,
            pstBlob->unShape.stWhc.u32Width);
        SAMPLE_SVP_TRACE_INFO("  - Stride: %d\n", pstBlob->u32Stride);
        SAMPLE_SVP_TRACE_INFO("  - PhyAddr: 0x%llx\n", pstBlob->u64PhyAddr);
        SAMPLE_SVP_TRACE_INFO("  - VirAddr: 0x%llx\n", pstBlob->u64VirAddr);
        
        /* 采样前32个数值 */
        if (pstBlob->enType == SVP_BLOB_TYPE_S32) {
            HI_S32 *ps32Data = (HI_S32 *)pstBlob->u64VirAddr;
            SAMPLE_SVP_TRACE_INFO("  - First 32 S32 values: ");
            for (HI_U32 j = 0; j < 32 && j < (pstBlob->unShape.stWhc.u32Chn * pstBlob->unShape.stWhc.u32Height * pstBlob->unShape.stWhc.u32Width); j++) {
                SAMPLE_SVP_TRACE_INFO("%d ", ps32Data[j]);
            }
            SAMPLE_SVP_TRACE_INFO("\n");
        } else if (pstBlob->enType == SVP_BLOB_TYPE_U8) {
            HI_U8 *pu8Data = (HI_U8 *)pstBlob->u64VirAddr;
            SAMPLE_SVP_TRACE_INFO("  - First 32 U8 values: ");
            for (HI_U32 j = 0; j < 32 && j < (pstBlob->unShape.stWhc.u32Chn * pstBlob->unShape.stWhc.u32Height * pstBlob->unShape.stWhc.u32Width); j++) {
                SAMPLE_SVP_TRACE_INFO("%d ", pu8Data[j]);
            }
            SAMPLE_SVP_TRACE_INFO("\n");
        }
    }
    
    SAMPLE_SVP_TRACE_INFO("=== End of NNIE Raw Output Analysis ===\n");
    
    /* 执行官方YOLOv3后处理 */
    SAMPLE_SVP_TRACE_INFO("YOLOv3 Face: Starting official YOLOv3 post-processing\n");
    s32Ret = SAMPLE_SVP_NNIE_Yolov3_GetResult(pstNnieParam, pstSoftwareParam);
    if (HI_SUCCESS != s32Ret) {
        SAMPLE_SVP_TRACE_ERR("YOLOv3 post-processing failed!\n");
        goto BGR_CLEANUP;
    }
    
    SAMPLE_SVP_TRACE_INFO("YOLOv3 Face: Official post-processing completed successfully\n");
    
    /* 转换结果到FaceBox格式 */
    SAMPLE_SVP_TRACE_INFO("YOLOv3 Face: Converting results to FaceBox format\n");
    ConvertOfficialYolov3ResultToFaceBox(pstSoftwareParam, faceBoxes, faceNum, imgWidth, imgHeight);
    
    SAMPLE_SVP_TRACE_INFO("YOLOv3 Face: Result conversion completed successfully\n");
    
    /* 输出检测统计信息 */
    if (*faceNum > 0) {
        HI_FLOAT minConf = 100.0f, maxConf = 0.0f, avgConf = 0.0f;
        for (HI_U32 i = 0; i < *faceNum; i++) {
            HI_FLOAT conf = faceBoxes[i].confidence;
            if (conf < minConf) minConf = conf;
            if (conf > maxConf) maxConf = conf;
            avgConf += conf;
        }
        avgConf /= *faceNum;
        
        SAMPLE_SVP_TRACE_INFO("Improved YOLOv3 Face inference completed - detected %d faces\n", *faceNum);
        for (HI_U32 i = 0; i < *faceNum; i++) {
            SAMPLE_SVP_TRACE_INFO("Face %d: pos=(%d,%d) size=%dx%d conf=%d%%\n", 
                i, faceBoxes[i].x, faceBoxes[i].y, 
                faceBoxes[i].width, faceBoxes[i].height,
                (int)faceBoxes[i].confidence);
        }
        SAMPLE_SVP_TRACE_INFO("Face detection stats: count=%d, conf_range=%.0f%%-%.0f%%, avg_conf=%.0f%%\n", 
            *faceNum, minConf, maxConf, avgConf);
    } else {
        SAMPLE_SVP_TRACE_INFO("Improved YOLOv3 Face inference completed - no faces detected\n");
    }
    
BGR_CLEANUP:
    /* 清理BGR缓冲区 */
    if (pu8VirAddr) {
        SAMPLE_SVP_TRACE_INFO("YOLOv3 Face: Cleaned up temporary BGR buffer\n");
        SAMPLE_COMM_SVP_FlushCache(u64PhyAddr, (void *)pu8VirAddr, u32Size);
        SAMPLE_COMM_SVP_Free(u64PhyAddr, (void *)pu8VirAddr);
    }
    
    return s32Ret;
}

static void ConvertOfficialYolov3ResultToFaceBox(SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam,
    FaceBox* faceBoxes, HI_U32* faceNum, HI_U32 imgWidth, HI_U32 imgHeight)
{
    HI_U32 totalBoxNum = 0;
    for (HI_U32 i = 0; i < pstSoftwareParam->stDstScore.unShape.stWhc.u32Height; i++) {
        HI_U32 classId = ((HI_U32 *)pstSoftwareParam->stDstScore.u64VirAddr)[i * 6];
        HI_U32 confidence = ((HI_U32 *)pstSoftwareParam->stDstScore.u64VirAddr)[i * 6 + 1];
        
        if (classId == 0 && confidence > FACE_DETECT_CONF_THRESH * 100) {
            // 获取边界框坐标
            HI_FLOAT *boxCoords = (HI_FLOAT *)pstSoftwareParam->stDstRoi.u64VirAddr + i * 4;
            HI_U32 x = (HI_U32)(boxCoords[0] * imgWidth);
            HI_U32 y = (HI_U32)(boxCoords[1] * imgHeight);
            HI_U32 width = (HI_U32)((boxCoords[2] - boxCoords[0]) * imgWidth);
            HI_U32 height = (HI_U32)((boxCoords[3] - boxCoords[1]) * imgHeight);
            
            // 填充FaceBox结构
            faceBoxes[totalBoxNum].x = x;
            faceBoxes[totalBoxNum].y = y;
            faceBoxes[totalBoxNum].width = width;
            faceBoxes[totalBoxNum].height = height;
            faceBoxes[totalBoxNum].confidence = confidence;
            
            totalBoxNum++;
            if (totalBoxNum >= FACE_DETECT_MAX_NUM) {
                break;
            }
        }
    }
    *faceNum = totalBoxNum;
} 