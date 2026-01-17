/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "face_detection_api.h"
#include "yolov3_face_detector.h"

/* 适配器：使用原有的YOLOv3实现 */

// 声明原有的函数（位于原文件中）
extern HI_S32 ImprovedYolo3FaceCreate(SAMPLE_SVP_NNIE_CFG_S** ppstNnieCfg, const char* modelFile);
extern void ImprovedYolo3FaceDestory(SAMPLE_SVP_NNIE_CFG_S* pstNnieCfg);
extern HI_S32 ImprovedYolo3FaceCalImg(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam,
    IVE_IMAGE_S *pstSrc, FaceBox* faceBoxes, HI_U32* faceNum, HI_U32 imgWidth, HI_U32 imgHeight);

/* YOLOv3检测器结构适配 */
struct YOLOv3FaceDetector {
    SAMPLE_SVP_NNIE_CFG_S* pstNnieCfg;
    FaceDetectionConfig config;
    FaceDetectionStatus status;
    FaceDetectionStats stats;
    HI_U32 logLevel;
    HI_U64 lastInferenceTime;
};

/* 创建检测器 */
YOLOv3FaceDetector* YOLOv3_CreateDetector(const char* modelPath, const FaceDetectionConfig* config)
{
    if (modelPath == NULL || config == NULL) {
        return NULL;
    }
    
    YOLOv3FaceDetector* detector = (YOLOv3FaceDetector*)malloc(sizeof(YOLOv3FaceDetector));
    if (detector == NULL) {
        return NULL;
    }
    
    memset(detector, 0, sizeof(YOLOv3FaceDetector));
    detector->config = *config;
    detector->status = FACE_DETECT_STATUS_UNINITIALIZED;
    detector->logLevel = 2; // 默认警告级别
    detector->stats.minInferenceTime = 0xFFFFFFFF;
    
    // 调用原有的创建函数
    HI_S32 ret = ImprovedYolo3FaceCreate(&detector->pstNnieCfg, modelPath);
    if (ret != HI_SUCCESS) {
        free(detector);
        return NULL;
    }
    
    detector->status = FACE_DETECT_STATUS_INITIALIZED;
    return detector;
}

/* 销毁检测器 */
void YOLOv3_DestroyDetector(YOLOv3FaceDetector* detector)
{
    if (detector == NULL) {
        return;
    }
    
    if (detector->pstNnieCfg != NULL) {
        ImprovedYolo3FaceDestory(detector->pstNnieCfg);
    }
    
    free(detector);
}

/* 执行推理 */
FaceDetectionErrorCode YOLOv3_Inference(YOLOv3FaceDetector* detector,
                                        const VIDEO_FRAME_INFO_S* inputFrame,
                                        FaceDetectionResult* result)
{
    if (detector == NULL || inputFrame == NULL || result == NULL) {
        return FACE_DETECT_ERR_NULL_PTR;
    }
    
    if (detector->status != FACE_DETECT_STATUS_INITIALIZED && 
        detector->status != FACE_DETECT_STATUS_RUNNING) {
        return FACE_DETECT_ERR_INVALID_PARAM;
    }
    
    HI_U64 startTime = YOLOv3_GetTimestamp();
    
    FaceBox tempFaces[FACE_DETECT_MAX_NUM];
    HI_U32 tempFaceNum = 0;
    
    // 内存映射管理变量
    HI_BOOL bNeedUnmap = HI_FALSE;
    HI_U8* virAddrY = NULL;
    HI_U8* virAddrUV = NULL;
    HI_U32 ySize = 0, uvSize = 0;
    
    // 转换VIDEO_FRAME_INFO_S到IVE_IMAGE_S格式
    IVE_IMAGE_S stSrcImg = {0};
    stSrcImg.enType = IVE_IMAGE_TYPE_YUV420SP; // 假设输入是YUV420SP格式
    stSrcImg.u32Width = inputFrame->stVFrame.u32Width;
    stSrcImg.u32Height = inputFrame->stVFrame.u32Height;
    stSrcImg.au32Stride[0] = inputFrame->stVFrame.u32Stride[0];
    stSrcImg.au32Stride[1] = inputFrame->stVFrame.u32Stride[1];
    stSrcImg.au64PhyAddr[0] = inputFrame->stVFrame.u64PhyAddr[0];
    stSrcImg.au64PhyAddr[1] = inputFrame->stVFrame.u64PhyAddr[1];
    
    // 检查并处理虚拟地址映射问题
    if (inputFrame->stVFrame.u64VirAddr[0] == 0 && inputFrame->stVFrame.u64PhyAddr[0] != 0) {
        // 如果虚拟地址为0但物理地址不为0，使用系统映射函数
        SAMPLE_PRT("Warning: Virtual address is 0, mapping physical address for inference\n");
        SAMPLE_PRT("  - Frame info: %ux%u, stride=%u,%u\n", 
                   inputFrame->stVFrame.u32Width, inputFrame->stVFrame.u32Height,
                   inputFrame->stVFrame.u32Stride[0], inputFrame->stVFrame.u32Stride[1]);
        SAMPLE_PRT("  - Physical addresses: 0x%llx, 0x%llx\n", 
                   inputFrame->stVFrame.u64PhyAddr[0], inputFrame->stVFrame.u64PhyAddr[1]);
        
        // 计算Y分量数据大小
        ySize = inputFrame->stVFrame.u32Stride[0] * inputFrame->stVFrame.u32Height;
        uvSize = inputFrame->stVFrame.u32Stride[1] * inputFrame->stVFrame.u32Height / 2;
        
        // 使用HI_MPI_SYS_Mmap映射物理地址到虚拟地址
        virAddrY = (HI_U8*)HI_MPI_SYS_Mmap(inputFrame->stVFrame.u64PhyAddr[0], ySize);
        virAddrUV = (HI_U8*)HI_MPI_SYS_Mmap(inputFrame->stVFrame.u64PhyAddr[1], uvSize);
        
        if (virAddrY == NULL || virAddrUV == NULL) {
            SAMPLE_PRT("Error: HI_MPI_SYS_Mmap failed for physical addresses\n");
            if (virAddrY != NULL) {
                HI_MPI_SYS_Munmap(virAddrY, ySize);
            }
            if (virAddrUV != NULL) {
                HI_MPI_SYS_Munmap(virAddrUV, uvSize);
            }
            return FACE_DETECT_ERR_INFERENCE_FAIL;
        }
        
        stSrcImg.au64VirAddr[0] = (HI_U64)(uintptr_t)virAddrY;
        stSrcImg.au64VirAddr[1] = (HI_U64)(uintptr_t)virAddrUV;
        bNeedUnmap = HI_TRUE;
        
        SAMPLE_PRT("Successfully mapped physical to virtual addresses: Y=0x%llx, UV=0x%llx\n",
                   stSrcImg.au64VirAddr[0], stSrcImg.au64VirAddr[1]);
        
    } else if (inputFrame->stVFrame.u64VirAddr[0] != 0) {
        // 虚拟地址已设置，直接使用
        stSrcImg.au64VirAddr[0] = inputFrame->stVFrame.u64VirAddr[0];
        stSrcImg.au64VirAddr[1] = inputFrame->stVFrame.u64VirAddr[1];
    } else {
        // 物理地址和虚拟地址都为0，这是错误状态
        SAMPLE_PRT("Error: Both physical and virtual addresses are 0\n");
        return FACE_DETECT_ERR_INVALID_PARAM;
    }
    
    // 获取图像尺寸
    HI_U32 imgWidth = inputFrame->stVFrame.u32Width;
    HI_U32 imgHeight = inputFrame->stVFrame.u32Height;
    
    // 详细调试信息：确认传递给推理函数的图像数据
    SAMPLE_PRT("=== Face Detection Adapter Debug Info ===\n");
    SAMPLE_PRT("Input Frame Info:\n");
    SAMPLE_PRT("  - Dimensions: %ux%u\n", imgWidth, imgHeight);
    SAMPLE_PRT("  - Original Virtual Addr: 0x%llx, 0x%llx\n", 
               inputFrame->stVFrame.u64VirAddr[0], inputFrame->stVFrame.u64VirAddr[1]);
    SAMPLE_PRT("  - Original Physical Addr: 0x%llx, 0x%llx\n", 
               inputFrame->stVFrame.u64PhyAddr[0], inputFrame->stVFrame.u64PhyAddr[1]);
    SAMPLE_PRT("IVE Image Info:\n");
    SAMPLE_PRT("  - Type: %d (YUV420SP=%d)\n", stSrcImg.enType, IVE_IMAGE_TYPE_YUV420SP);
    SAMPLE_PRT("  - Dimensions: %ux%u\n", stSrcImg.u32Width, stSrcImg.u32Height);
    SAMPLE_PRT("  - Virtual Addr: 0x%llx, 0x%llx\n", stSrcImg.au64VirAddr[0], stSrcImg.au64VirAddr[1]);
    SAMPLE_PRT("  - Physical Addr: 0x%llx, 0x%llx\n", stSrcImg.au64PhyAddr[0], stSrcImg.au64PhyAddr[1]);
    SAMPLE_PRT("  - Strides: %u, %u\n", stSrcImg.au32Stride[0], stSrcImg.au32Stride[1]);
    SAMPLE_PRT("  - Memory mapping used: %s\n", bNeedUnmap ? "YES" : "NO");
    SAMPLE_PRT("==========================================\n");
    
    // 调用改进版YOLOv3人脸检测
    SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam = (SAMPLE_SVP_NNIE_PARAM_S *)detector->pstNnieCfg;
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S stSoftwareParam = {0};
    
    HI_S32 ret = ImprovedYolo3FaceCalImg(pstNnieParam, 
                                        &stSoftwareParam,
                                        &stSrcImg,
                                        tempFaces,
                                        &tempFaceNum,
                                        imgWidth,
                                        imgHeight);
    
    HI_U64 endTime = YOLOv3_GetTimestamp();
    HI_U32 inferenceTime = (HI_U32)(endTime - startTime);
    
    if (ret != HI_SUCCESS) {
        YOLOv3_UpdateStats(detector, inferenceTime, 0, HI_FALSE);
        // 清理内存映射（错误路径）
        if (bNeedUnmap == HI_TRUE) {
            if (virAddrY != NULL) {
                HI_MPI_SYS_Munmap(virAddrY, ySize);
            }
            if (virAddrUV != NULL) {
                HI_MPI_SYS_Munmap(virAddrUV, uvSize);
            }
        }
        return FACE_DETECT_ERR_INFERENCE_FAIL;
    }
    
    // 填充结果
    result->faceNum = (tempFaceNum > FACE_DETECT_MAX_NUM) ? FACE_DETECT_MAX_NUM : tempFaceNum;
    result->imgWidth = inputFrame->stVFrame.u32Width;
    result->imgHeight = inputFrame->stVFrame.u32Height;
    result->timestamp = endTime;
    
    for (HI_U32 i = 0; i < result->faceNum; i++) {
        result->faces[i] = tempFaces[i];
    }
    
    // 更新统计信息
    YOLOv3_UpdateStats(detector, inferenceTime, result->faceNum, HI_TRUE);
    
    // 清理内存映射
    if (bNeedUnmap == HI_TRUE) {
        if (virAddrY != NULL) {
            HI_MPI_SYS_Munmap(virAddrY, ySize);
        }
        if (virAddrUV != NULL) {
            HI_MPI_SYS_Munmap(virAddrUV, uvSize);
        }
        SAMPLE_PRT("Successfully unmapped virtual addresses\n");
    }
    
    return FACE_DETECT_SUCCESS;
}

/* 更新配置 */
FaceDetectionErrorCode YOLOv3_UpdateConfig(YOLOv3FaceDetector* detector, const FaceDetectionConfig* config)
{
    if (detector == NULL || config == NULL) {
        return FACE_DETECT_ERR_NULL_PTR;
    }
    
    detector->config = *config;
    return FACE_DETECT_SUCCESS;
} 