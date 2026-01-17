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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <sys/prctl.h>
#include <math.h>
#include <assert.h>

#include "hi_common.h"
#include "hi_comm_sys.h"
#include "hi_comm_svp.h"
#include "sample_comm_svp.h"
#include "hi_comm_ive.h"
#include "sample_svp_nnie_software.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

/* 本地函数声明 */
static int LocalFrmToRgbImg(VIDEO_FRAME_INFO_S* srcFrm, IVE_IMAGE_S *dstImg);
static int LocalIveImgCreate(IVE_IMAGE_S* img, IVE_IMAGE_TYPE_E enType, HI_U32 width, HI_U32 height);
static void LocalIveImgDestroy(IVE_IMAGE_S* img);
static void DirectYolo3FaceFetchRes(SVP_BLOB_S *pstDstScore, SVP_BLOB_S *pstDstRoi, SVP_BLOB_S *pstClassRoiNum,
    FaceBox* faceBoxes, HI_U32* faceNum, HI_U32 imgWidth, HI_U32 imgHeight, int maxFaceNum);
static HI_S32 ConvertOfficialYolov3ResultToFaceBox(SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam,
    FaceDetectionResult *pstFaceResult, HI_U32 u32ClassNum, HI_FLOAT f32ScaleX, HI_FLOAT f32ScaleY);
static int LocalRgbResize(const IVE_IMAGE_S* srcImg, IVE_IMAGE_S* dstImg,
    HI_U32 dstWidth, HI_U32 dstHeight);

#define USLEEP_TIME   100 // 100: usleep time, in microseconds

#define ARRAY_SUBSCRIPT_0     0
#define ARRAY_SUBSCRIPT_1     1
#define ARRAY_SUBSCRIPT_2     2
#define ARRAY_SUBSCRIPT_3     3
#define ARRAY_SUBSCRIPT_4     4
#define ARRAY_SUBSCRIPT_5     5
#define ARRAY_SUBSCRIPT_6     6
#define ARRAY_SUBSCRIPT_7     7
#define ARRAY_SUBSCRIPT_8     8
#define ARRAY_SUBSCRIPT_9     9

#define ARRAY_SUBSCRIPT_OFFSET_1    1
#define ARRAY_SUBSCRIPT_OFFSET_2    2
#define ARRAY_SUBSCRIPT_OFFSET_3    3

#define THRESH_MIN         0.25

/*
 * CNN 参数
 * CNN parameter
 */
static SAMPLE_SVP_NNIE_MODEL_S g_stCnnModel = {0};
static SAMPLE_SVP_NNIE_PARAM_S g_stCnnNnieParam = {0};
static SAMPLE_SVP_NNIE_CNN_SOFTWARE_PARAM_S g_stCnnSoftwareParam = {0};

/*
 * Yolov2 参数
 * Yolov2 parameter
 */
static SAMPLE_SVP_NNIE_MODEL_S g_stYolov2Model = {0};
static SAMPLE_SVP_NNIE_PARAM_S g_stYolov2NnieParam = {0};
static SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S g_stYolov2SoftwareParam = {0};

/*
 * YOLOv3人脸检测全局变量
 * YOLOv3 face detection global variables
 */
static SAMPLE_SVP_NNIE_MODEL_S g_stYolov3FaceModel;
static SAMPLE_SVP_NNIE_PARAM_S g_stYolov3FaceNnieParam;
static SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S g_stYolov3FaceSoftwareParam;

/*
 * 函数：Cnn software参数初始化
 * function : Cnn software parameter init
 */
static HI_S32 SampleSvpNnieCnnSoftwareParaInit(SAMPLE_SVP_NNIE_CFG_S* pstNnieCfg,
    SAMPLE_SVP_NNIE_PARAM_S *pstCnnPara, SAMPLE_SVP_NNIE_CNN_SOFTWARE_PARAM_S* pstCnnSoftWarePara)
{
    HI_U32 u32GetTopNMemSize;
    HI_U32 u32GetTopBufSize;
    HI_U32 u32GetTopFrameSize;
    HI_U32 u32TotalSize;
    HI_U32 u32ClassNum = pstCnnPara->pstModel->astSeg[0].astDstNode[0].unShape.stWhc.u32Width;
    HI_U64 u64PhyAddr = 0;
    HI_U8* pu8VirAddr = NULL;
    HI_S32 s32Ret;

    /*
     * 获取内存大小
     * Get mem size
     */
    u32GetTopFrameSize = pstCnnSoftWarePara->u32TopN*sizeof(SAMPLE_SVP_NNIE_CNN_GETTOPN_UNIT_S);
    u32GetTopNMemSize = SAMPLE_SVP_NNIE_ALIGN16(u32GetTopFrameSize)*pstNnieCfg->u32MaxInputNum;
    u32GetTopBufSize = u32ClassNum*sizeof(SAMPLE_SVP_NNIE_CNN_GETTOPN_UNIT_S);
    u32TotalSize = u32GetTopNMemSize + u32GetTopBufSize;

    /*
     * 在用户态分配MMZ内存
     * Malloc memory in user mode
     */
    s32Ret = SAMPLE_COMM_SVP_MallocMem("SAMPLE_CNN_INIT", NULL, (HI_U64*)&u64PhyAddr,
        (void**)&pu8VirAddr, u32TotalSize);
    SAMPLE_SVP_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,Malloc memory failed!\n");
    memset_s(pu8VirAddr, u32TotalSize, 0, u32TotalSize);

    /*
     * 初始化GetTopN参数
     * Init GetTopN param
     */
    pstCnnSoftWarePara->stGetTopN.u32Num = pstNnieCfg->u32MaxInputNum;
    pstCnnSoftWarePara->stGetTopN.unShape.stWhc.u32Chn = 1;
    pstCnnSoftWarePara->stGetTopN.unShape.stWhc.u32Height = 1;
    pstCnnSoftWarePara->stGetTopN.unShape.stWhc.u32Width = u32GetTopFrameSize / sizeof(HI_U32);
    pstCnnSoftWarePara->stGetTopN.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32GetTopFrameSize);
    pstCnnSoftWarePara->stGetTopN.u64PhyAddr = u64PhyAddr;
    pstCnnSoftWarePara->stGetTopN.u64VirAddr = (HI_U64)(HI_UL)pu8VirAddr;

    /*
     * 初始化AssistBuf参数
     * Init AssistBuf
     */
    pstCnnSoftWarePara->stAssistBuf.u32Size = u32GetTopBufSize;
    pstCnnSoftWarePara->stAssistBuf.u64PhyAddr = u64PhyAddr + u32GetTopNMemSize;
    pstCnnSoftWarePara->stAssistBuf.u64VirAddr = (HI_U64)(HI_UL)pu8VirAddr + u32GetTopNMemSize;

    return s32Ret;
}

/*
 * 函数：Cnn software参数去初始化
 * function : Cnn software deinit
 */
static HI_S32 SampleSvpNnieCnnSoftwareDeinit(SAMPLE_SVP_NNIE_CNN_SOFTWARE_PARAM_S* pstCnnSoftWarePara)
{
    HI_S32 s32Ret = HI_SUCCESS;
    SAMPLE_SVP_CHECK_EXPR_RET(pstCnnSoftWarePara == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstCnnSoftWarePara can't be NULL!\n");
    if (pstCnnSoftWarePara->stGetTopN.u64PhyAddr != 0 && pstCnnSoftWarePara->stGetTopN.u64VirAddr != 0) {
        SAMPLE_SVP_MMZ_FREE(pstCnnSoftWarePara->stGetTopN.u64PhyAddr,
            pstCnnSoftWarePara->stGetTopN.u64VirAddr);
        pstCnnSoftWarePara->stGetTopN.u64PhyAddr = 0;
        pstCnnSoftWarePara->stGetTopN.u64VirAddr = 0;
    }
    return s32Ret;
}

/*
 * 函数：Cnn去初始化
 * function : Cnn Deinit
 */
static HI_S32 SampleSvpNnieCnnDeinit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_CNN_SOFTWARE_PARAM_S* pstSoftWareParam, SAMPLE_SVP_NNIE_MODEL_S* pstNnieModel)
{
    HI_S32 s32Ret = HI_SUCCESS;
    /*
     * SAMPLE_SVP_NNIE_PARAM_S参数去初始化
     * Hardware param deinit
     */
    if (pstNnieParam != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_ParamDeinit(pstNnieParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_COMM_SVP_NNIE_ParamDeinit failed!\n");
    }
    /*
     * SAMPLE_SVP_NNIE_CNN_SOFTWARE_PARAM_S参数去初始化
     * Software param deinit
     */
    if (pstSoftWareParam != NULL) {
        s32Ret = SampleSvpNnieCnnSoftwareDeinit(pstSoftWareParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SampleSvpNnieCnnSoftwareDeinit failed!\n");
    }
    /*
     * SAMPLE_SVP_NNIE_MODEL_S参数去初始化
     * Model deinit
     */
    if (pstNnieModel != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_UnloadModel(pstNnieModel);
        SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_COMM_SVP_NNIE_UnloadModel failed!\n");
    }
    return s32Ret;
}

/*
 * 函数：Cnn参数初始化
 * function : Cnn Param init
 */
static HI_S32 SampleSvpNnieCnnParamInit(SAMPLE_SVP_NNIE_CFG_S* pstNnieCfg,
    SAMPLE_SVP_NNIE_PARAM_S *pstCnnPara, SAMPLE_SVP_NNIE_CNN_SOFTWARE_PARAM_S* pstCnnSoftWarePara)
{
    HI_S32 s32Ret;
    /*
     * 初始化hardware参数
     * Init hardware param
     */
    s32Ret = SAMPLE_COMM_SVP_NNIE_ParamInit(pstNnieCfg, pstCnnPara);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_COMM_SVP_NNIE_ParamInit failed!\n", s32Ret);

    /*
     * 初始化software参数
     * Init software param
     */
    if (pstCnnSoftWarePara != NULL) {
        s32Ret = SampleSvpNnieCnnSoftwareParaInit(pstNnieCfg, pstCnnPara, pstCnnSoftWarePara);
        SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error(%#x),SampleSvpNnieCnnSoftwareParaInit failed!\n", s32Ret);
    }

    return s32Ret;
INIT_FAIL_0:
    s32Ret = SampleSvpNnieCnnDeinit(pstCnnPara, pstCnnSoftWarePara, NULL);
    SAMPLE_SVP_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SampleSvpNnieCnnDeinit failed!\n", s32Ret);
    return HI_FAILURE;
}

/*
 * 基于模型文件创建CNN模型
 * Create CNN model based mode file
 */
int CnnCreate(SAMPLE_SVP_NNIE_CFG_S **model, const char* modelFile)
{
    SAMPLE_SVP_NNIE_CFG_S *self;
    HI_U32 u32PicNum = 1;
    HI_S32 s32Ret;

    self = (SAMPLE_SVP_NNIE_CFG_S*)malloc(sizeof(*self));
    HI_ASSERT(self);
    if (memset_s(self, sizeof(*self), 0x00, sizeof(*self)) != EOK) {
        HI_ASSERT(0);
    }
    /*
     * 设置配置参数
     * Set configuration parameter
     */
    self->pszPic = NULL;
    self->u32MaxInputNum = u32PicNum; // max input image num in each batch
    self->u32MaxRoiNum = 0;
    self->aenNnieCoreId[0] = SVP_NNIE_ID_0; // set NNIE core
    g_stCnnSoftwareParam.u32TopN = 5; // 5: value of the u32TopN

    /*
     * 加载CNN模型
     * Load cnn model
     */
    SAMPLE_SVP_TRACE_INFO("Cnn Load model!\n");
    s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel((char*)modelFile, &g_stCnnModel);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, CNN_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_COMM_SVP_NNIE_LoadModel failed!\n");

    /*
     * CNN参数初始化
     * Cnn软件参数设置在SampleSvpNnieCnnSoftwareParaInit,
     * 如果用户更改了网络结构，请确保
     * SampleSvpNnieCnnSoftwareParaInit函数中的参数设置是正确的
     *
     * CNN parameter initialization
     * Cnn software parameters are set in SampleSvpNnieCnnSoftwareParaInit,
     * if user has changed net struct, please make sure the parameter settings in
     * SampleSvpNnieCnnSoftwareParaInit function are correct
     */
    SAMPLE_SVP_TRACE_INFO("Cnn parameter initialization!\n");
    g_stCnnNnieParam.pstModel = &g_stCnnModel.stModel;
    s32Ret = SampleSvpNnieCnnParamInit(self, &g_stCnnNnieParam, &g_stCnnSoftwareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, CNN_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SampleSvpNnieCnnParamInit failed!\n");

    /*
     * 模型关键数据
     * Model important information
     */
    SAMPLE_PRT("model={ type=%x, frmNum=%u, chnNum=%u, w=%u, h=%u, stride=%u }\n",
        g_stCnnNnieParam.astSegData[0].astSrc[0].enType,
        g_stCnnNnieParam.astSegData[0].astSrc[0].u32Num,
        g_stCnnNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Chn,
        g_stCnnNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Width,
        g_stCnnNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Height,
        g_stCnnNnieParam.astSegData[0].astSrc[0].u32Stride);

    /*
     * 记录TskBuf地址信息
     * Record TskBuf address information
     */
    s32Ret = HI_MPI_SVP_NNIE_AddTskBuf(&(g_stCnnNnieParam.astForwardCtrl[0].stTskBuf));
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, CNN_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,HI_MPI_SVP_NNIE_AddTskBuf failed!\n");
    *model = self;
    return 0;

    CNN_FAIL_0:
        SampleSvpNnieCnnDeinit(&g_stCnnNnieParam, &g_stCnnSoftwareParam, &g_stCnnModel);
        *model = NULL;
        return -1;
}

/*
 * 销毁CNN模型
 * Destroy CNN model
 */
void CnnDestroy(SAMPLE_SVP_NNIE_CFG_S *self)
{
    HI_S32 s32Ret;

    /*
     * 移除TskBuf地址信息
     * Remove TskBuf address information
     */
    s32Ret = HI_MPI_SVP_NNIE_RemoveTskBuf(&(g_stCnnNnieParam.astForwardCtrl[0].stTskBuf));
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, CNN_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,HI_MPI_SVP_NNIE_RemoveTskBuf failed!\n");

    CNN_FAIL_0:
        SampleSvpNnieCnnDeinit(&g_stCnnNnieParam, &g_stCnnSoftwareParam, &g_stCnnModel);
        free(self);
}

static HI_S32 FillNnieByImg(SAMPLE_SVP_NNIE_CFG_S* pstNnieCfg,
    SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, int segId, int nodeId, const IVE_IMAGE_S *img)
{
    HI_U32 i;
    HI_U32 j;
    HI_U32 n;
    HI_U32 u32Height = 0;
    HI_U32 u32Width = 0;
    HI_U32 u32Chn = 0;
    HI_U32 u32Stride = 0;
    HI_U32 u32VarSize;
    HI_U8 *pu8PicAddr = NULL;

    /*
     * 获取数据大小
     * Get data size
     */
    if (SVP_BLOB_TYPE_U8 <= pstNnieParam->astSegData[segId].astSrc[nodeId].enType &&
        SVP_BLOB_TYPE_YVU422SP >= pstNnieParam->astSegData[segId].astSrc[nodeId].enType) {
        u32VarSize = sizeof(HI_U8);
    } else {
        u32VarSize = sizeof(HI_U32);
    }

    /*
     * 填充源数据
     * Fill src data
     */
    if (SVP_BLOB_TYPE_SEQ_S32 == pstNnieParam->astSegData[segId].astSrc[nodeId].enType) {
        HI_ASSERT(0);
    } else {
        u32Height = pstNnieParam->astSegData[segId].astSrc[nodeId].unShape.stWhc.u32Height;
        u32Width = pstNnieParam->astSegData[segId].astSrc[nodeId].unShape.stWhc.u32Width;
        u32Chn = pstNnieParam->astSegData[segId].astSrc[nodeId].unShape.stWhc.u32Chn;
        u32Stride = pstNnieParam->astSegData[segId].astSrc[nodeId].u32Stride;
        pu8PicAddr = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U8,
            pstNnieParam->astSegData[segId].astSrc[nodeId].u64VirAddr);

        if (SVP_BLOB_TYPE_YVU420SP == pstNnieParam->astSegData[segId].astSrc[nodeId].enType) {
            HI_ASSERT(pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num == 1);
            for (n = 0; n < pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num; n++) {
                // Y
                const uint8_t *srcData = (const uint8_t*)(uintptr_t)img->au64VirAddr[0];
                HI_ASSERT(srcData);
                for (j = 0; j < u32Height; j++) {
                    if (memcpy_s(pu8PicAddr, u32Width * u32VarSize, srcData, u32Width * u32VarSize) != EOK) {
                        HI_ASSERT(0);
                    }
                    pu8PicAddr += u32Stride;
                    srcData += img->au32Stride[0];
                }
                // UV
                srcData = (const uint8_t*)(uintptr_t)img->au64VirAddr[1];
                HI_ASSERT(srcData);
                for (j = 0; j < u32Height / 2; j++) { // 2: 1/2Height
                    if (memcpy_s(pu8PicAddr, u32Width * u32VarSize, srcData, u32Width * u32VarSize) != EOK) {
                        HI_ASSERT(0);
                    }
                    pu8PicAddr += u32Stride;
                    srcData += img->au32Stride[1];
                }
            }
        } else if (SVP_BLOB_TYPE_YVU422SP == pstNnieParam->astSegData[segId].astSrc[nodeId].enType) {
            HI_ASSERT(0);
        } else {
            for (n = 0; n < pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num; n++) {
                for (i = 0; i < u32Chn; i++) {
                    const uint8_t *srcData = (const uint8_t*)(uintptr_t)img->au64VirAddr[i];
                    HI_ASSERT(srcData);
                    for (j = 0; j < u32Height; j++) {
                        if (memcpy_s(pu8PicAddr, u32Width * u32VarSize, srcData, u32Width * u32VarSize) != EOK) {
                            HI_ASSERT(0);
                        }
                        pu8PicAddr += u32Stride;
                        srcData += img->au32Stride[i];
                    }
                }
            }
        }

        SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[segId].astSrc[nodeId].u64PhyAddr,
            SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID, pstNnieParam->astSegData[segId].astSrc[nodeId].u64VirAddr),
            pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num*u32Chn*u32Height*u32Stride);
    }

    return HI_SUCCESS;
}

void CnnFetchRes(SVP_BLOB_S *pstGetTopN, HI_U32 u32TopN, RecogNumInfo resBuf[], int resSize, int* resLen)
{
    HI_ASSERT(pstGetTopN);
    HI_U32 i;
    HI_U32 j = 0;
    HI_U32 *pu32Tmp = NULL;
    HI_U32 u32Stride = pstGetTopN->u32Stride;
    if (memset_s(resBuf, resSize * sizeof(resBuf[0]), 0x00, resSize * sizeof(resBuf[0])) != EOK) {
        HI_ASSERT(0);
    }

    int resId = 0;
    pu32Tmp = (HI_U32*)((HI_UL)pstGetTopN->u64VirAddr + j * u32Stride);
    for (i = 0; i < u32TopN * 2 && resId < resSize; i += 2, resId++) { // 2: u32TopN*2
        resBuf[resId].num = pu32Tmp[i];
        resBuf[resId].score = pu32Tmp[i + 1];
    }
    *resLen = resId;
}

/*
 * 函数：NNIE网络预测
 * function : NNIE Forward
 */
static HI_S32 SAMPLE_SVP_NNIE_Forward(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S* pstInputDataIdx,
    SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S* pstProcSegIdx, HI_BOOL bInstant)
{
    HI_S32 s32Ret = HI_SUCCESS;
    HI_U32 i;
    HI_U32 j;
    HI_BOOL bFinish = HI_FALSE;
    SVP_NNIE_HANDLE hSvpNnieHandle = 0;
    HI_U32 u32TotalStepNum = 0;

    SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].stTskBuf.u64PhyAddr,
        SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
        pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].stTskBuf.u64VirAddr),
        pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].stTskBuf.u32Size);

    for (i = 0; i < pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].u32DstNum; i++) {
        if (pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].enType == SVP_BLOB_TYPE_SEQ_S32) {
            for (j = 0; j < pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num; j++) {
                u32TotalStepNum += *(SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U32,
                    pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stSeq.u64VirAddrStep) + j);
            }
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                u32TotalStepNum*pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        } else {
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num*
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Chn*
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Height*
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        }
    }

    /*
     * 根据节点名称设置输入blob
     * Set input blob according to node name
     */
    if (pstInputDataIdx->u32SegIdx != pstProcSegIdx->u32SegIdx) {
        for (i = 0; i < pstNnieParam->pstModel->astSeg[pstProcSegIdx->u32SegIdx].u16SrcNum; i++) {
            for (j = 0; j < pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].u16DstNum; j++) {
                if (strncmp(pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].astDstNode[j].szName,
                    pstNnieParam->pstModel->astSeg[pstProcSegIdx->u32SegIdx].astSrcNode[i].szName,
                    SVP_NNIE_NODE_NAME_LEN) == 0) {
                    pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astSrc[i] =
                        pstNnieParam->astSegData[pstInputDataIdx->u32SegIdx].astDst[j];
                    break;
                }
            }
            SAMPLE_SVP_CHECK_EXPR_RET((j == pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].u16DstNum),
                HI_FAILURE, SAMPLE_SVP_ERR_LEVEL_ERROR, "Error,can't find %d-th seg's %d-th src blob!\n",
                pstProcSegIdx->u32SegIdx, i);
        }
    }

    /*
     * 多节点输入输出的CNN类型网络预测
     * CNN-type network prediction with multi-node input and output
     */
    s32Ret = HI_MPI_SVP_NNIE_Forward(&hSvpNnieHandle,
        pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astSrc,
        pstNnieParam->pstModel, pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst,
        &pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx], bInstant);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,HI_MPI_SVP_NNIE_Forward failed!\n");

    if (bInstant) {
        /*
         * 查询任务是否完成
         * Query whether the task is completed
         */
        while (HI_ERR_SVP_NNIE_QUERY_TIMEOUT == (s32Ret =
            HI_MPI_SVP_NNIE_Query(pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].enNnieId,
            hSvpNnieHandle, &bFinish, HI_TRUE))) {
            usleep(USLEEP_TIME);
            SAMPLE_SVP_TRACE(SAMPLE_SVP_ERR_LEVEL_INFO,
                "HI_MPI_SVP_NNIE_Query Query timeout!\n");
        }
    }
    u32TotalStepNum = 0;

    for (i = 0; i < pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].u32DstNum; i++) {
        if (SVP_BLOB_TYPE_SEQ_S32 == pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].enType) {
            for (j = 0; j < pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num; j++) {
                u32TotalStepNum += *(SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U32,
                    pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stSeq.u64VirAddrStep) + j);
            }
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                u32TotalStepNum*pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        } else {
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num*
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Chn*
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Height*
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        }
    }

    return s32Ret;
}

/*
 * 对一帧图像进行推理
 * Calculate a frame of image
 */
int CnnCalImg(SAMPLE_SVP_NNIE_CFG_S* self,
    const IVE_IMAGE_S *img, RecogNumInfo resBuf[], int resSize, int* resLen)
{
    HI_S32 s32Ret;
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = {0};
    SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S stProcSegIdx = {0};

    /*
     * 填充源数据
     * Fill src data
     */
    self->pszPic = NULL;
    stInputDataIdx.u32SegIdx = 0;
    stInputDataIdx.u32NodeIdx = 0;
    s32Ret = FillNnieByImg(self, &g_stCnnNnieParam, 0, 0, img);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, CNN_FAIL_1, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_FillSrcData failed!\n");

    /*
     * NNIE推理(process the 0-th segment)
     * NNIE process(process the 0-th segment)
     */
    stProcSegIdx.u32SegIdx = 0;
    s32Ret = SAMPLE_SVP_NNIE_Forward(&g_stCnnNnieParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, CNN_FAIL_1, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_Forward failed!\n");

    /*
     * CPU处理
     * 如果用户更改了网络结构，请确保SAMPLE_SVP_NNIE_Cnn_GetTopN函数的输入数据是正确的
     *
     * Software process
     * if user has changed net struct, please make sure SAMPLE_SVP_NNIE_Cnn_GetTopN
     * function's input datas are correct
     */
    s32Ret = SAMPLE_SVP_NNIE_Cnn_GetTopN(&g_stCnnNnieParam, &g_stCnnSoftwareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, CNN_FAIL_1, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_CnnGetTopN failed!\n");

    /*
     * 打印结果
     * Print result
     */
    CnnFetchRes(&g_stCnnSoftwareParam.stGetTopN, g_stCnnSoftwareParam.u32TopN, resBuf, resSize, resLen);
    return 0;

    CNN_FAIL_1:
        return -1;
}

/*
 * 函数：Yolov2 software参数初始化
 * function : Yolov2 software param init
 */
static HI_S32 SampleSvpNnieYolov2SoftwareInit(SAMPLE_SVP_NNIE_CFG_S* pstCfg,
    SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S* pstSoftWareParam)
{
    HI_S32 s32Ret;
    HI_U32 u32ClassNum = 0;
    HI_U32 u32BboxNum;
    HI_U32 u32TotalSize = 0;
    HI_U32 u32DstRoiSize;
    HI_U32 u32DstScoreSize;
    HI_U32 u32ClassRoiNumSize;
    HI_U32 u32TmpBufTotalSize;
    HI_U64 u64PhyAddr = 0;
    HI_U8* pu8VirAddr = NULL;

    pstSoftWareParam->u32OriImHeight = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Height;
    pstSoftWareParam->u32OriImWidth = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Width;
    
    // YOLOv3优化配置：对于416x416输入，使用13x13网格进行最终检测
    // 这是YOLOv3最粗粒度的特征图，适合检测较大的人脸
    pstSoftWareParam->u32BboxNumEachGrid = 3; // YOLOv3每个网格通常3个anchor
    pstSoftWareParam->u32ClassNum = 1; // 人脸类别数保持1
    pstSoftWareParam->u32GridNumHeight = 13; // 13x13网格（对应416/32=13）
    pstSoftWareParam->u32GridNumWidth = 13;   // 13x13网格
    
    // 调整阈值：YOLOv3人脸检测优化
    pstSoftWareParam->u32NmsThresh = (HI_U32)(0.4f*SAMPLE_SVP_NNIE_QUANT_BASE);    // NMS阈值提高到40%
    pstSoftWareParam->u32ConfThresh = (HI_U32)(0.15f*SAMPLE_SVP_NNIE_QUANT_BASE);  // 置信度降低到15%，检测更多小人脸
    pstSoftWareParam->u32MaxRoiNum = 20;  // 增加最大检测数量，适合多人脸场景
    
    // YOLOv3人脸检测专用anchor biases
    // 这些值通常根据人脸数据集训练得出，适合不同尺寸的人脸
    pstSoftWareParam->af32Bias[0] = 0.28;  // 小人脸anchor
    pstSoftWareParam->af32Bias[1] = 0.35;
    pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_2] = 0.67;  // 中等人脸anchor  
    pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_3] = 0.83;
    pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_4] = 1.25;  // 大人脸anchor
    pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_5] = 1.56;
    pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_6] = 0;     // YOLOv3只需要6个bias值
    pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_7] = 0;
    pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_8] = 0;
    pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_9] = 0;

    /*
     * 申请辅助内存空间
     * Malloc assist buffer memory
     */
    u32ClassNum = pstSoftWareParam->u32ClassNum + 1;
    u32BboxNum = pstSoftWareParam->u32BboxNumEachGrid*pstSoftWareParam->u32GridNumHeight*
        pstSoftWareParam->u32GridNumWidth;
    u32TmpBufTotalSize = SAMPLE_SVP_NNIE_Yolov2_GetResultTmpBuf(pstSoftWareParam);
    u32DstRoiSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * u32BboxNum * sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
    u32DstScoreSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * u32BboxNum * sizeof(HI_U32));
    u32ClassRoiNumSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
    u32TotalSize = u32TotalSize + u32DstRoiSize + u32DstScoreSize + u32ClassRoiNumSize + u32TmpBufTotalSize;
    s32Ret = SAMPLE_COMM_SVP_MallocCached("SAMPLE_YOLOV2_INIT", NULL, (HI_U64 *)&u64PhyAddr, (void **)&pu8VirAddr,
        u32TotalSize);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,Malloc memory failed!\n");
    (HI_VOID)memset_s(pu8VirAddr, u32TotalSize, 0, u32TotalSize);
    SAMPLE_COMM_SVP_FlushCache(u64PhyAddr, (void *)pu8VirAddr, u32TotalSize);

    /*
     * 设置每个tmp buffer地址
     * Set each tmp buffer addr
     */
    pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr = u64PhyAddr;
    pstSoftWareParam->stGetResultTmpBuf.u64VirAddr = SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr);

    /*
     * 设置结果blob
     * Set result blob
     */
    pstSoftWareParam->stDstRoi.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stDstRoi.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize;
    pstSoftWareParam->stDstRoi.u64VirAddr =
        SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr + u32TmpBufTotalSize);
    pstSoftWareParam->stDstRoi.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum *
        u32BboxNum * sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
    pstSoftWareParam->stDstRoi.u32Num = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Width =
        u32ClassNum * u32BboxNum*SAMPLE_SVP_NNIE_COORDI_NUM;

    pstSoftWareParam->stDstScore.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stDstScore.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize;
    pstSoftWareParam->stDstScore.u64VirAddr =
        SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr + u32TmpBufTotalSize + u32DstRoiSize);
    pstSoftWareParam->stDstScore.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * u32BboxNum * sizeof(HI_U32));
    pstSoftWareParam->stDstScore.u32Num = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Width = u32ClassNum*u32BboxNum;

    pstSoftWareParam->stClassRoiNum.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stClassRoiNum.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize +
        u32DstRoiSize + u32DstScoreSize;
    pstSoftWareParam->stClassRoiNum.u64VirAddr =
        SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr + u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize);
    pstSoftWareParam->stClassRoiNum.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum*sizeof(HI_U32));
    pstSoftWareParam->stClassRoiNum.u32Num = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Width = u32ClassNum;

    return s32Ret;
}

/*
 * 函数：Yolov2 software参数去初始化
 * function : Yolov2 software param Deinit
 */
static HI_S32 SampleSvpNnieYolov2SoftwareDeinit(SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S* pstSoftWareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    SAMPLE_SVP_CHECK_EXPR_RET(pstSoftWareParam == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstSoftWareParam can't be NULL!\n");
    if (pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr != 0 && pstSoftWareParam->stGetResultTmpBuf.u64VirAddr != 0) {
        SAMPLE_SVP_MMZ_FREE(pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr,
            pstSoftWareParam->stGetResultTmpBuf.u64VirAddr);
        pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr = 0;
        pstSoftWareParam->stGetResultTmpBuf.u64VirAddr = 0;
        pstSoftWareParam->stDstRoi.u64PhyAddr = 0;
        pstSoftWareParam->stDstRoi.u64VirAddr = 0;
        pstSoftWareParam->stDstScore.u64PhyAddr = 0;
        pstSoftWareParam->stDstScore.u64VirAddr = 0;
        pstSoftWareParam->stClassRoiNum.u64PhyAddr = 0;
        pstSoftWareParam->stClassRoiNum.u64VirAddr = 0;
    }
    return s32Ret;
}

/*
 * 函数：Yolov2去初始化
 * function : Yolov2 Deinit
 */
static HI_S32 SampleSvpNnieYolov2Deinit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S* pstSoftWareParam, SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel)
{
    HI_S32 s32Ret = HI_SUCCESS;
    /*
     * SAMPLE_SVP_NNIE_PARAM_S参数去初始化
     * Hardware param deinit
     */
    if (pstNnieParam != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_ParamDeinit(pstNnieParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_COMM_SVP_NNIE_ParamDeinit failed!\n");
    }
    /*
     * SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S参数去初始化
     * Software deinit
     */
    if (pstSoftWareParam != NULL) {
        s32Ret = SampleSvpNnieYolov2SoftwareDeinit(pstSoftWareParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SampleSvpNnieYolov2SoftwareDeinit failed!\n");
    }

    /*
     * SAMPLE_SVP_NNIE_MODEL_S参数去初始化
     * Model deinit
     */
    if (pstNnieModel != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_UnloadModel(pstNnieModel);
        SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_COMM_SVP_NNIE_UnloadModel failed!\n");
    }
    return s32Ret;
}

/*
 * 函数：Yolov2参数初始化
 * function : Yolov2 Param init
 */
static HI_S32 SampleSvpNnieYolov2ParamInit(SAMPLE_SVP_NNIE_CFG_S* pstCfg,
    SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S* pstSoftWareParam)
{
    HI_S32 s32Ret;
    /*
     * 初始化hardware参数
     * Init hardware param
     */
    s32Ret = SAMPLE_COMM_SVP_NNIE_ParamInit(pstCfg, pstNnieParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_COMM_SVP_NNIE_ParamInit failed!\n", s32Ret);

    /*
     * 初始化software参数
     * Init software param
     */
    s32Ret = SampleSvpNnieYolov2SoftwareInit(pstCfg, pstNnieParam, pstSoftWareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SampleSvpNnieYolov2SoftwareInit failed!\n", s32Ret);
    return s32Ret;
INIT_FAIL_0:
    s32Ret = SampleSvpNnieYolov2Deinit(pstNnieParam, pstSoftWareParam, NULL);
    SAMPLE_SVP_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SampleSvpNnieYolov2Deinit failed!\n", s32Ret);
    return HI_FAILURE;
}

/*
 * 函数：基于模型文件创建Yolov2模型
 * function : Creat Yolov2 model basad mode file
 */
int Yolo2Create(SAMPLE_SVP_NNIE_CFG_S **model, const char* modelFile)
{
    SAMPLE_SVP_NNIE_CFG_S *self;
    HI_U32 u32PicNum = 1;
    HI_S32 s32Ret;

    self = (SAMPLE_SVP_NNIE_CFG_S*)malloc(sizeof(*self));
    HI_ASSERT(self);
    memset_s(self, sizeof(*self), 0x00, sizeof(*self));

    /*
     * 设置配置参数
     * Set configuration parameter
     */
    self->pszPic = NULL;
    self->u32MaxInputNum = u32PicNum; // max input image num in each batch
    self->u32MaxRoiNum = 0;
    self->aenNnieCoreId[0] = SVP_NNIE_ID_0; // set NNIE core

    /*
     * 加载Yolov2模型
     * Load Yolov2 model
     */
    SAMPLE_SVP_TRACE_INFO("Yolov2 Load model!\n");
    s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel((char*)modelFile, &g_stYolov2Model);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, SAMPLE_COMM_SVP_NNIE_LoadModel failed!\n");

    /*
     * Yolov2参数初始化
     * Yolov2软件参数设置在SampleSvpNnieYolov2SoftwareInit,
     * 如果用户更改了网络结构，请确保
     * SampleSvpNnieYolov2SoftwareInit函数中的参数设置是正确的
     *
     * Yolov2 parameter initialization
     * Yolov2 software parameters are set in SampleSvpNnieYolov2SoftwareInit,
     * if user has changed net struct, please make sure the parameter settings in
     * SampleSvpNnieYolov2SoftwareInit function are correct
     */
    SAMPLE_SVP_TRACE_INFO("Yolov2 parameter initialization!\n");
    g_stYolov2NnieParam.pstModel = &g_stYolov2Model.stModel;
    s32Ret = SampleSvpNnieYolov2ParamInit(self, &g_stYolov2NnieParam, &g_stYolov2SoftwareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SampleSvpNnieYolov2ParamInit failed!\n");

    /*
     * 模型关键数据
     * Model important information
     */
    SAMPLE_PRT("model.base={ type=%x, frmNum=%u, chnNum=%u, w=%u, h=%u, stride=%u }\n",
        g_stYolov2NnieParam.astSegData[0].astSrc[0].enType,
        g_stYolov2NnieParam.astSegData[0].astSrc[0].u32Num,
        g_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Chn,
        g_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Width,
        g_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Height,
        g_stYolov2NnieParam.astSegData[0].astSrc[0].u32Stride);
    SAMPLE_PRT("model.soft={ class=%u, ori.w=%u, ori.h=%u, bnum=%u, \
        grid.w=%u, grid.h=%u, nmsThresh=%u, confThresh=%u, u32MaxRoiNum=%u }\n",
        g_stYolov2SoftwareParam.u32ClassNum,
        g_stYolov2SoftwareParam.u32OriImWidth,
        g_stYolov2SoftwareParam.u32OriImHeight,
        g_stYolov2SoftwareParam.u32BboxNumEachGrid,
        g_stYolov2SoftwareParam.u32GridNumWidth,
        g_stYolov2SoftwareParam.u32GridNumHeight,
        g_stYolov2SoftwareParam.u32NmsThresh,
        g_stYolov2SoftwareParam.u32ConfThresh,
        g_stYolov2SoftwareParam.u32MaxRoiNum);

    *model = self;
    return 0;

YOLOV2_FAIL_0:
    SAMPLE_PRT("Yolo2Create SampleSvpNnieYolov2Deinit\n");
    SampleSvpNnieYolov2Deinit(&g_stYolov2NnieParam, &g_stYolov2SoftwareParam, &g_stYolov2Model);
    *model = NULL;
    return -1;
}

/*
 * 销毁Yolov2模型
 * Destroy Yolov2 model
 */
void Yolo2Destory(SAMPLE_SVP_NNIE_CFG_S *self)
{
    SAMPLE_PRT("Yolo2 deinit start\n");
    SampleSvpNnieYolov2Deinit(&g_stYolov2NnieParam, &g_stYolov2SoftwareParam, &g_stYolov2Model);
    SAMPLE_COMM_SVP_CheckSysExit();
    free(self);
    SAMPLE_PRT("Yolo2 deinit success\n");
}

/*
 * 获取结果
 * Fetch result
 */
static void Yolo2FetchRes(SVP_BLOB_S *pstDstScore, SVP_BLOB_S *pstDstRoi, SVP_BLOB_S *pstClassRoiNum,
    DetectObjInfo resBuf[], int resSize, int* resLen)
{
    HI_U32 i;
    HI_U32 j;
    HI_U32 u32RoiNumBias = 0;
    HI_U32 u32ScoreBias;
    HI_U32 u32BboxBias;
    HI_FLOAT f32Score;
    HI_S32* ps32Score = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstScore->u64VirAddr);
    HI_S32* ps32Roi = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstRoi->u64VirAddr);
    HI_S32* ps32ClassRoiNum = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstClassRoiNum->u64VirAddr);
    HI_U32 u32ClassNum = pstClassRoiNum->unShape.stWhc.u32Width;

    HI_ASSERT(u32ClassNum == 2); // 2: the number of class
    HI_ASSERT(resSize > 0);
    int resId = 0;
    *resLen = 0;
    memset_s(resBuf, resSize * sizeof(resBuf[0]), 0x00, resSize * sizeof(resBuf[0]));

    u32RoiNumBias += ps32ClassRoiNum[0];
    for (i = 1; i < u32ClassNum; i++) {
        u32ScoreBias = u32RoiNumBias;
        u32BboxBias = u32RoiNumBias * SAMPLE_SVP_NNIE_COORDI_NUM;
        
        for (j = 0; j < (HI_U32)ps32ClassRoiNum[i]; j++) {
            f32Score = (HI_FLOAT)ps32Score[u32ScoreBias + j] / SAMPLE_SVP_NNIE_QUANT_BASE;
            if (f32Score < THRESH_MIN) {
                break;
            }
            if (resId >= resSize) {
                SAMPLE_PRT("yolo2 resBuf full\n");
                break;
            }
            
            resBuf[resId].cls = 1; // 人脸类别
            resBuf[resId].score = f32Score;

            RectBox *box = &resBuf[resId].box;
            box->xmin = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM];
            box->ymin = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + ARRAY_SUBSCRIPT_OFFSET_1];
            box->xmax = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + ARRAY_SUBSCRIPT_OFFSET_2];
            box->ymax = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + ARRAY_SUBSCRIPT_OFFSET_3];
            
            if (box->xmin >= box->xmax || box->ymin >= box->ymax) {
                SAMPLE_PRT("yolo1_orig: {%d, %d, %d, %d}, %f, discard for coord ERR\n",
                    box->xmin, box->ymin, box->xmax, box->ymax, f32Score);
            } else {
                resId++;
            }
        }
        u32RoiNumBias += ps32ClassRoiNum[i];
    }

    *resLen = resId;
}

/*
 * 对一帧yuv图片进行推理
 * Calculation yuv image
 */
int Yolo2CalImg(SAMPLE_SVP_NNIE_CFG_S* self,
    const IVE_IMAGE_S *img, DetectObjInfo resBuf[], int resSize, int* resLen)
{
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = {0};
    SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S stProcSegIdx = {0};
    HI_S32 s32Ret;

    /*
     * 填充源数据
     * Fill src data
     */
    self->pszPic = NULL;
    stInputDataIdx.u32SegIdx = 0;
    stInputDataIdx.u32NodeIdx = 0;

    s32Ret = FillNnieByImg(self, &g_stYolov2NnieParam, 0, 0, img);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_FillSrcData failed!\n");

    /*
     * NNIE推理(process the 0-th segment)
     * NNIE process(process the 0-th segment)
     */
    stProcSegIdx.u32SegIdx = 0;
    s32Ret = SAMPLE_SVP_NNIE_Forward(&g_stYolov2NnieParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_Forward failed!\n");

    /*
     * CPU处理
     * 如果用户更改了网络结构，请确保SAMPLE_SVP_NNIE_Yolov2_GetResult函数的输入数据是正确的
     *
     * Software process
     * if user has changed net struct, please make sure SAMPLE_SVP_NNIE_Yolov2_GetResult
     * function's input datas are correct
     */
    s32Ret = SAMPLE_SVP_NNIE_Yolov2_GetResult(&g_stYolov2NnieParam, &g_stYolov2SoftwareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_Yolov2_GetResult failed!\n");

    // 获取YOLOv2检测结果
    Yolo2FetchRes(&g_stYolov2SoftwareParam.stDstScore,
        &g_stYolov2SoftwareParam.stDstRoi, &g_stYolov2SoftwareParam.stClassRoiNum, 
        resBuf, resSize, resLen);
    
    return HI_SUCCESS;

YOLOV2_FAIL_0:
    return HI_FAILURE;
}

/*
 * 本地YUV到BGR格式转换函数
 * Local YUV to BGR format conversion function
 */
static int LocalFrmToRgbImg(VIDEO_FRAME_INFO_S* srcFrm, IVE_IMAGE_S *dstImg)
{
    HI_S32 s32Ret;
    IVE_HANDLE iveHnd;
    IVE_SRC_IMAGE_S srcImg = {0};
    HI_BOOL finish;

    if (srcFrm == NULL || dstImg == NULL) {
        SAMPLE_PRT("Error: Invalid parameters for YUV to BGR conversion\n");
        return HI_FAILURE;
    }

    /* 设置源图像参数 */
    srcImg.u32Width = srcFrm->stVFrame.u32Width;
    srcImg.u32Height = srcFrm->stVFrame.u32Height;
    
    PIXEL_FORMAT_E enPixelFormat = srcFrm->stVFrame.enPixelFormat;
    if (enPixelFormat == PIXEL_FORMAT_YVU_SEMIPLANAR_420) {
        srcImg.enType = IVE_IMAGE_TYPE_YUV420SP;
    } else if (enPixelFormat == PIXEL_FORMAT_YVU_SEMIPLANAR_422) {
        srcImg.enType = IVE_IMAGE_TYPE_YUV422SP;
    } else {
        SAMPLE_PRT("Error: Unsupported pixel format: %d\n", enPixelFormat);
        return HI_FAILURE;
    }

    /* 复制地址信息 */
    srcImg.au64PhyAddr[0] = srcFrm->stVFrame.u64PhyAddr[0];
    srcImg.au64VirAddr[0] = srcFrm->stVFrame.u64VirAddr[0];
    srcImg.au32Stride[0] = srcFrm->stVFrame.u32Stride[0];
    srcImg.au64PhyAddr[1] = srcFrm->stVFrame.u64PhyAddr[1];
    srcImg.au64VirAddr[1] = srcFrm->stVFrame.u64VirAddr[1];
    srcImg.au32Stride[1] = srcFrm->stVFrame.u32Stride[1];

    /* 创建BGR目标图像 */
    s32Ret = LocalIveImgCreate(dstImg, IVE_IMAGE_TYPE_U8C3_PLANAR, srcImg.u32Width, srcImg.u32Height);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: LocalIveImgCreate failed, ret=%#x\n", s32Ret);
        return s32Ret;
    }

    /* 执行颜色空间转换 */
    IVE_CSC_CTRL_S stCSCCtrl = { IVE_CSC_MODE_PIC_BT601_YUV2RGB };
    s32Ret = HI_MPI_IVE_CSC(&iveHnd, &srcImg, dstImg, &stCSCCtrl, HI_TRUE);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: HI_MPI_IVE_CSC failed, ret=%#x\n", s32Ret);
        LocalIveImgDestroy(dstImg);
        return s32Ret;
    }

    /* 等待转换完成 */
    s32Ret = HI_MPI_IVE_Query(iveHnd, &finish, HI_TRUE);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: HI_MPI_IVE_Query failed, ret=%#x\n", s32Ret);
        LocalIveImgDestroy(dstImg);
        return s32Ret;
    }

    /* 若模型要求 BGR 顺序，则在 Planar 模式下交换 R/B 两个通道平面地址 */
    if (dstImg->enType == IVE_IMAGE_TYPE_U8C3_PLANAR) {
        /* 默认 CSC 输出顺序为 R(plane0), G(plane1), B(plane2)，现改为 B, G, R */
        HI_U64 tmpPhy = dstImg->au64PhyAddr[0];
        HI_U64 tmpVir = dstImg->au64VirAddr[0];
        dstImg->au64PhyAddr[0] = dstImg->au64PhyAddr[2];
        dstImg->au64VirAddr[0] = dstImg->au64VirAddr[2];
        dstImg->au64PhyAddr[2] = tmpPhy;
        dstImg->au64VirAddr[2] = tmpVir;
        /* stride 对三个平面相同，可不交换；如后续需要，可在此处理 */
    }

    return HI_SUCCESS;
}

/*
 * 本地图像创建函数
 * Local image creation function
 */
static int LocalIveImgCreate(IVE_IMAGE_S* img, IVE_IMAGE_TYPE_E enType, HI_U32 width, HI_U32 height)
{
    HI_S32 s32Ret;
    HI_U32 u32Size = 0;
    HI_U64 u64PhyAddr = 0;
    HI_U8 *pu8VirAddr = NULL;

    if (img == NULL) {
        return HI_FAILURE;
    }

    memset_s(img, sizeof(*img), 0, sizeof(*img));

    img->enType = enType;
    img->u32Width = width;
    img->u32Height = height;

    switch (enType) {
        case IVE_IMAGE_TYPE_U8C3_PLANAR:
            img->au32Stride[0] = SAMPLE_SVP_NNIE_ALIGN16(width);
            img->au32Stride[1] = SAMPLE_SVP_NNIE_ALIGN16(width);
            img->au32Stride[2] = SAMPLE_SVP_NNIE_ALIGN16(width);
            u32Size = img->au32Stride[0] * height * 3; /* 3 channels */
            break;
        case IVE_IMAGE_TYPE_U8C3_PACKAGE:
            img->au32Stride[0] = SAMPLE_SVP_NNIE_ALIGN16(width * 3); /* 3 channels packed */
            u32Size = img->au32Stride[0] * height;
            break;
        case IVE_IMAGE_TYPE_YUV420SP:
            img->au32Stride[0] = SAMPLE_SVP_NNIE_ALIGN16(width);
            img->au32Stride[1] = SAMPLE_SVP_NNIE_ALIGN16(width);
            u32Size = img->au32Stride[0] * height * 3 / 2; /* Y + UV */
            break;
        default:
            SAMPLE_PRT("Error: Unsupported image type: %d\n", enType);
            return HI_FAILURE;
    }

    s32Ret = SAMPLE_COMM_SVP_MallocMem("LOCAL_IVE_IMG", NULL, &u64PhyAddr, (HI_VOID **)&pu8VirAddr, u32Size);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: SAMPLE_COMM_SVP_MallocMem failed, ret=%#x\n", s32Ret);
        return s32Ret;
    }

    if (enType == IVE_IMAGE_TYPE_U8C3_PLANAR) {
        HI_U32 u32ChannelSize = img->au32Stride[0] * height;
        img->au64PhyAddr[0] = u64PhyAddr;
        img->au64VirAddr[0] = (HI_U64)(HI_UINTPTR_T)pu8VirAddr;
        img->au64PhyAddr[1] = u64PhyAddr + u32ChannelSize;
        img->au64VirAddr[1] = (HI_U64)(HI_UINTPTR_T)(pu8VirAddr + u32ChannelSize);
        img->au64PhyAddr[2] = u64PhyAddr + u32ChannelSize * 2;
        img->au64VirAddr[2] = (HI_U64)(HI_UINTPTR_T)(pu8VirAddr + u32ChannelSize * 2);
    } else {
        img->au64PhyAddr[0] = u64PhyAddr;
        img->au64VirAddr[0] = (HI_U64)(HI_UINTPTR_T)pu8VirAddr;
        if (enType == IVE_IMAGE_TYPE_YUV420SP) {
            HI_U32 u32YSize = img->au32Stride[0] * height;
            img->au64PhyAddr[1] = u64PhyAddr + u32YSize;
            img->au64VirAddr[1] = (HI_U64)(HI_UINTPTR_T)(pu8VirAddr + u32YSize);
        }
    }

    return HI_SUCCESS;
}

/*
 * 本地图像销毁函数
 * Local image destruction function
 */
static void LocalIveImgDestroy(IVE_IMAGE_S* img)
{
    if (img == NULL) {
        return;
    }

    if (img->au64PhyAddr[0] != 0 && img->au64VirAddr[0] != 0) {
        SAMPLE_SVP_MMZ_FREE(img->au64PhyAddr[0], img->au64VirAddr[0]);
    }

    memset_s(img, sizeof(*img), 0, sizeof(*img));
}

/*
 * YOLOv3人脸检测软件参数初始化（改进版本）
 * YOLOv3 face detection software parameter initialization (improved version)
 */
static HI_S32 SampleSvpNnieYolov3FaceSoftwareInit(SAMPLE_SVP_NNIE_CFG_S* pstCfg,
    SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S* pstSoftWareParam)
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

    /* 参数有效性检查 */
    SAMPLE_SVP_CHECK_EXPR_RET(pstCfg == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstCfg can't be NULL!\n");
    SAMPLE_SVP_CHECK_EXPR_RET(pstNnieParam == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstNnieParam can't be NULL!\n");
    SAMPLE_SVP_CHECK_EXPR_RET(pstSoftWareParam == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstSoftWareParam can't be NULL!\n");

    /* YOLOv3人脸检测专用参数配置 - 基于NNIE官方实现优化 */
    pstSoftWareParam->u32OriImHeight = YOLO3_FACE_HEIGHT;
    pstSoftWareParam->u32OriImWidth = YOLO3_FACE_WIDTH;
    pstSoftWareParam->u32BboxNumEachGrid = 3;  // YOLOv3每个网格3个anchor
    pstSoftWareParam->u32ClassNum = 1;         // 人脸检测：只有人脸类(1) = 1个检测类别（NNIE官方函数不需要背景类）
    
    /* YOLOv3的3个检测尺度 - 根据输入分辨率416×416计算 */
    pstSoftWareParam->au32GridNumHeight[0] = YOLO3_FACE_HEIGHT / 32;  // 13 - 粗尺度：检测大人脸
    pstSoftWareParam->au32GridNumHeight[1] = YOLO3_FACE_HEIGHT / 16;  // 26 - 中尺度：检测中等人脸  
    pstSoftWareParam->au32GridNumHeight[2] = YOLO3_FACE_HEIGHT / 8;   // 52 - 细尺度：检测小人脸
    pstSoftWareParam->au32GridNumWidth[0] = YOLO3_FACE_WIDTH / 32;    // 13
    pstSoftWareParam->au32GridNumWidth[1] = YOLO3_FACE_WIDTH / 16;    // 26
    pstSoftWareParam->au32GridNumWidth[2] = YOLO3_FACE_WIDTH / 8;     // 52
    
    /* 阈值设置 - 使用量化值，与NNIE官方实现保持一致 */
    pstSoftWareParam->u32NmsThresh = (HI_U32)(YOLO3_FACE_NMS_THRESH * SAMPLE_SVP_NNIE_QUANT_BASE);
    pstSoftWareParam->u32ConfThresh = (HI_U32)(YOLO3_FACE_CONF_THRESH * SAMPLE_SVP_NNIE_QUANT_BASE);
    pstSoftWareParam->u32MaxRoiNum = YOLO3_FACE_MAX_DETECTIONS;
    
    /* YOLOv3人脸检测专用anchor biases - 基于COCO人脸数据优化的anchor */
    /* 第0层（13×13）：检测大人脸 (stride=32) */
    pstSoftWareParam->af32Bias[0][0] = 116.0f;  // 大人脸anchor 1
    pstSoftWareParam->af32Bias[0][1] = 90.0f;
    pstSoftWareParam->af32Bias[0][2] = 156.0f;  // 大人脸anchor 2
    pstSoftWareParam->af32Bias[0][3] = 198.0f;
    pstSoftWareParam->af32Bias[0][4] = 373.0f;  // 大人脸anchor 3
    pstSoftWareParam->af32Bias[0][5] = 326.0f;
    
    /* 第1层（26×26）：检测中等人脸 (stride=16) */
    pstSoftWareParam->af32Bias[1][0] = 30.0f;   // 中等人脸anchor 1
    pstSoftWareParam->af32Bias[1][1] = 61.0f;
    pstSoftWareParam->af32Bias[1][2] = 62.0f;   // 中等人脸anchor 2
    pstSoftWareParam->af32Bias[1][3] = 45.0f;
    pstSoftWareParam->af32Bias[1][4] = 59.0f;   // 中等人脸anchor 3
    pstSoftWareParam->af32Bias[1][5] = 119.0f;
    
    /* 第2层（52×52）：检测小人脸 (stride=8) */
    pstSoftWareParam->af32Bias[2][0] = 10.0f;   // 小人脸anchor 1
    pstSoftWareParam->af32Bias[2][1] = 13.0f;
    pstSoftWareParam->af32Bias[2][2] = 16.0f;   // 小人脸anchor 2
    pstSoftWareParam->af32Bias[2][3] = 30.0f;
    pstSoftWareParam->af32Bias[2][4] = 33.0f;   // 小人脸anchor 3
    pstSoftWareParam->af32Bias[2][5] = 23.0f;

    /* 内存分配逻辑 - 参考NNIE官方实现 */
    u32ClassNum = pstSoftWareParam->u32ClassNum;  /* 类别数已包含背景类 */

    /* 检查模型输出blob数量 - 确保YOLOv3模型有3个输出层 */
    SAMPLE_SVP_CHECK_EXPR_RET(pstNnieParam->pstModel->astSeg[0].u16DstNum < YOLO3_FACE_SCALE_NUM,
        HI_FAILURE, SAMPLE_SVP_ERR_LEVEL_ERROR, 
        "Error,YOLOv3 model should have at least %d output blobs, but got %d!\n",
        YOLO3_FACE_SCALE_NUM, pstNnieParam->pstModel->astSeg[0].u16DstNum);
        
    /* 计算临时缓冲区大小 - 使用NNIE官方函数 */
    u32TmpBufTotalSize = SAMPLE_SVP_NNIE_Yolov3_GetResultTmpBuf(pstNnieParam, pstSoftWareParam);
    SAMPLE_SVP_CHECK_EXPR_RET(u32TmpBufTotalSize == 0, HI_ERR_SVP_NNIE_ILLEGAL_PARAM, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, SAMPLE_SVP_NNIE_Yolov3_GetResultTmpBuf failed!\n");
        
    SAMPLE_PRT("YOLOv3 Face: Tmp buffer size calculated: %u bytes\n", u32TmpBufTotalSize);
        
    /* 计算各个结果buffer的大小 - 使用安全的内存对齐 */
    u32DstRoiSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32MaxRoiNum * sizeof(HI_U32) *
        SAMPLE_SVP_NNIE_COORDI_NUM);
    u32DstScoreSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32MaxRoiNum * sizeof(HI_U32));
    u32ClassRoiNumSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
    u32TotalSize = u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize + u32ClassRoiNumSize;
    
    SAMPLE_PRT("YOLOv3 Face: Memory layout calculation:\n");
    SAMPLE_PRT("  - TmpBuf: %u bytes\n", u32TmpBufTotalSize);
    SAMPLE_PRT("  - DstRoi: %u bytes (classes=%u, maxRoi=%u, coords=%u)\n", 
        u32DstRoiSize, u32ClassNum, pstSoftWareParam->u32MaxRoiNum, SAMPLE_SVP_NNIE_COORDI_NUM);
    SAMPLE_PRT("  - DstScore: %u bytes\n", u32DstScoreSize);
    SAMPLE_PRT("  - ClassRoiNum: %u bytes\n", u32ClassRoiNumSize);
    SAMPLE_PRT("  - Total: %u bytes\n", u32TotalSize);
    
    /* 分配缓存内存 - 使用缓存一致性内存 */
    s32Ret = SAMPLE_COMM_SVP_MallocCached("SAMPLE_YOLOV3_FACE_INIT", NULL, 
        (HI_U64 *)&u64PhyAddr, (void **)&pu8VirAddr, u32TotalSize);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,Malloc memory failed!\n");
    
    /* 内存初始化 */
    (HI_VOID)memset_s(pu8VirAddr, u32TotalSize, 0, u32TotalSize);
    SAMPLE_COMM_SVP_FlushCache(u64PhyAddr, (void *)pu8VirAddr, u32TotalSize);

    /* 设置临时缓存区地址 */
    pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr = u64PhyAddr;
    pstSoftWareParam->stGetResultTmpBuf.u64VirAddr = SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr);
    pstSoftWareParam->stGetResultTmpBuf.u32Size = u32TmpBufTotalSize;

    /* 设置检测框结果blob */
    pstSoftWareParam->stDstRoi.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stDstRoi.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize;
    pstSoftWareParam->stDstRoi.u64VirAddr =
        SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr + u32TmpBufTotalSize);
    pstSoftWareParam->stDstRoi.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32MaxRoiNum *
        sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
    pstSoftWareParam->stDstRoi.u32Num = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Width =
        u32ClassNum * pstSoftWareParam->u32MaxRoiNum * SAMPLE_SVP_NNIE_COORDI_NUM;

    /* 设置置信度分数结果blob */
    pstSoftWareParam->stDstScore.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stDstScore.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize;
    pstSoftWareParam->stDstScore.u64VirAddr =
        SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr + u32TmpBufTotalSize + u32DstRoiSize);
    pstSoftWareParam->stDstScore.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32MaxRoiNum * sizeof(HI_U32));
    pstSoftWareParam->stDstScore.u32Num = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Width = u32ClassNum * pstSoftWareParam->u32MaxRoiNum;

    /* 设置类别ROI数量结果blob */
    pstSoftWareParam->stClassRoiNum.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stClassRoiNum.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize;
    pstSoftWareParam->stClassRoiNum.u64VirAddr =
        SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr + u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize);
    pstSoftWareParam->stClassRoiNum.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum*sizeof(HI_U32));
    pstSoftWareParam->stClassRoiNum.u32Num = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Width = u32ClassNum;

    /* 输出详细的Blob设置信息用于调试 */
    SAMPLE_PRT("YOLOv3 Face: Blob configurations:\n");
    SAMPLE_PRT("  - DstRoi: type=%d, addr=0x%llx, stride=%u, shape=%ux%ux%u\n",
        pstSoftWareParam->stDstRoi.enType, pstSoftWareParam->stDstRoi.u64PhyAddr,
        pstSoftWareParam->stDstRoi.u32Stride,
        pstSoftWareParam->stDstRoi.unShape.stWhc.u32Width,
        pstSoftWareParam->stDstRoi.unShape.stWhc.u32Height,
        pstSoftWareParam->stDstRoi.unShape.stWhc.u32Chn);
    SAMPLE_PRT("  - DstScore: type=%d, addr=0x%llx, stride=%u, shape=%ux%ux%u\n",
        pstSoftWareParam->stDstScore.enType, pstSoftWareParam->stDstScore.u64PhyAddr,
        pstSoftWareParam->stDstScore.u32Stride,
        pstSoftWareParam->stDstScore.unShape.stWhc.u32Width,
        pstSoftWareParam->stDstScore.unShape.stWhc.u32Height,
        pstSoftWareParam->stDstScore.unShape.stWhc.u32Chn);
    SAMPLE_PRT("  - ClassRoiNum: type=%d, addr=0x%llx, stride=%u, shape=%ux%ux%u\n",
        pstSoftWareParam->stClassRoiNum.enType, pstSoftWareParam->stClassRoiNum.u64PhyAddr,
        pstSoftWareParam->stClassRoiNum.u32Stride,
        pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Width,
        pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Height,
        pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Chn);
    
    SAMPLE_PRT("YOLOv3 Face software parameters initialized successfully\n");
    SAMPLE_PRT("  - Image size: %ux%u\n", pstSoftWareParam->u32OriImWidth, pstSoftWareParam->u32OriImHeight);
    SAMPLE_PRT("  - Grid sizes: %ux%u, %ux%u, %ux%u\n", 
        pstSoftWareParam->au32GridNumWidth[0], pstSoftWareParam->au32GridNumHeight[0],
        pstSoftWareParam->au32GridNumWidth[1], pstSoftWareParam->au32GridNumHeight[1],
        pstSoftWareParam->au32GridNumWidth[2], pstSoftWareParam->au32GridNumHeight[2]);
    SAMPLE_PRT("  - Memory allocated: %u bytes\n", u32TotalSize);

    return s32Ret;
}

/*
 * YOLOv3人脸检测软件参数去初始化
 * YOLOv3 face detection software param deinit
 */
static HI_S32 SampleSvpNnieYolov3FaceSoftwareDeinit(SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S* pstSoftWareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    SAMPLE_SVP_CHECK_EXPR_RET(pstSoftWareParam == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstSoftWareParam can't be NULL!\n");
    if (pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr != 0 && pstSoftWareParam->stGetResultTmpBuf.u64VirAddr != 0) {
        SAMPLE_SVP_MMZ_FREE(pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr,
            pstSoftWareParam->stGetResultTmpBuf.u64VirAddr);
        pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr = 0;
        pstSoftWareParam->stGetResultTmpBuf.u64VirAddr = 0;
        pstSoftWareParam->stDstRoi.u64PhyAddr = 0;
        pstSoftWareParam->stDstRoi.u64VirAddr = 0;
        pstSoftWareParam->stDstScore.u64PhyAddr = 0;
        pstSoftWareParam->stDstScore.u64VirAddr = 0;
        pstSoftWareParam->stClassRoiNum.u64PhyAddr = 0;
        pstSoftWareParam->stClassRoiNum.u64VirAddr = 0;
    }
    return s32Ret;
}

/*
 * YOLOv3人脸检测去初始化
 * YOLOv3 face detection deinit
 */
static HI_S32 SampleSvpNnieYolov3FaceDeinit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S* pstSoftWareParam, SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel)
{
    HI_S32 s32Ret = HI_SUCCESS;
    
    // Hardware param deinit
    if (pstNnieParam != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_ParamDeinit(pstNnieParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_COMM_SVP_NNIE_ParamDeinit failed!\n");
    }
    
    // Software deinit
    if (pstSoftWareParam != NULL) {
        s32Ret = SampleSvpNnieYolov3FaceSoftwareDeinit(pstSoftWareParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SampleSvpNnieYolov3FaceSoftwareDeinit failed!\n");
    }

    // Model deinit
    if (pstNnieModel != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_UnloadModel(pstNnieModel);
        SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_COMM_SVP_NNIE_UnloadModel failed!\n");
    }
    return s32Ret;
}

/*
 * YOLOv3人脸检测参数初始化
 * YOLOv3 face detection param init
 */
static HI_S32 SampleSvpNnieYolov3FaceParamInit(SAMPLE_SVP_NNIE_CFG_S* pstCfg,
    SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S* pstSoftWareParam)
{
    HI_S32 s32Ret;
    
    // 初始化hardware参数
    s32Ret = SAMPLE_COMM_SVP_NNIE_ParamInit(pstCfg, pstNnieParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_COMM_SVP_NNIE_ParamInit failed!\n", s32Ret);

    // 初始化software参数
    s32Ret = SampleSvpNnieYolov3FaceSoftwareInit(pstCfg, pstNnieParam, pstSoftWareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SampleSvpNnieYolov3FaceSoftwareInit failed!\n", s32Ret);
    return s32Ret;
    
INIT_FAIL_0:
    s32Ret = SampleSvpNnieYolov3FaceDeinit(pstNnieParam, pstSoftWareParam, NULL);
    SAMPLE_SVP_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SampleSvpNnieYolov3FaceDeinit failed!\n", s32Ret);
    return HI_FAILURE;
}

/*
 * 创建改进版YOLOv3人脸检测模型（基于官方YOLOv3实现）
 * Create improved YOLOv3 face detection model (based on official YOLOv3 implementation)
 */
int ImprovedYolo3FaceCreate(SAMPLE_SVP_NNIE_CFG_S **model, const char* modelFile)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_U32 u32PicNum = 1;
    HI_S32 s32Ret;

    /* 参数有效性检查 */
    if (model == NULL) {
        SAMPLE_PRT("Error: model parameter cannot be NULL\n");
        return HI_FAILURE;
    }
    
    if (modelFile == NULL) {
        SAMPLE_PRT("Error: modelFile parameter cannot be NULL\n");
        return HI_FAILURE;
    }

    /* 检查模型文件是否存在 */
    if (access(modelFile, F_OK) != 0) {
        SAMPLE_PRT("Error: Model file does not exist: %s\n", modelFile);
        return HI_FAILURE;
    }

    SAMPLE_PRT("YOLOv3 Face detect init start, model file: %s\n", modelFile);

    /* 分配配置结构体内存 */
    self = (SAMPLE_SVP_NNIE_CFG_S*)malloc(sizeof(*self));
    if (self == NULL) {
        SAMPLE_PRT("Error: malloc SAMPLE_SVP_NNIE_CFG_S failed\n");
        return HI_FAILURE;
    }
    memset_s(self, sizeof(*self), 0x00, sizeof(*self));

    /* 初始化基本配置参数 */
    self->pszPic = NULL;
    self->u32MaxInputNum = u32PicNum;
    self->u32MaxRoiNum = 0;
    self->aenNnieCoreId[0] = SVP_NNIE_ID_0;


    /* 加载YOLOv3模型 */
    SAMPLE_SVP_TRACE_INFO("YOLOv3 Face Load model!\n");
    s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel((char*)modelFile, &g_stYolov3FaceModel);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: SAMPLE_COMM_SVP_NNIE_LoadModel failed, ret=%#x\n", s32Ret);
        SAMPLE_PRT("  - Check if model file format is correct\n");
        SAMPLE_PRT("  - Check if model file is not corrupted\n");
        SAMPLE_PRT("  - Check if NNIE hardware is available\n");
        goto YOLOV3_FACE_FAIL_0;
    }

    /* 验证模型基本信息 */
    if (g_stYolov3FaceModel.stModel.u32NetSegNum == 0) {
        SAMPLE_PRT("Error: Invalid model - no network segments found\n");
        goto YOLOV3_FACE_FAIL_1;
    }
    
    if (g_stYolov3FaceModel.stModel.astSeg[0].u16SrcNum == 0) {
        SAMPLE_PRT("Error: Invalid model - no input nodes found\n");
        goto YOLOV3_FACE_FAIL_1;
    }
    
    if (g_stYolov3FaceModel.stModel.astSeg[0].u16DstNum < YOLO3_FACE_SCALE_NUM) {
        SAMPLE_PRT("Warning: Model has %u output nodes, expected at least %u for YOLOv3\n",
            g_stYolov3FaceModel.stModel.astSeg[0].u16DstNum, YOLO3_FACE_SCALE_NUM);
        SAMPLE_PRT("  - This may be a simplified YOLOv3 model or YOLOv2 model\n");
        SAMPLE_PRT("  - Will attempt to use compatible processing\n");
    }

    /* YOLOv3参数初始化 */
    SAMPLE_SVP_TRACE_INFO("YOLOv3 Face parameter initialization!\n");
    g_stYolov3FaceNnieParam.pstModel = &g_stYolov3FaceModel.stModel;
    
    s32Ret = SampleSvpNnieYolov3FaceParamInit(self, &g_stYolov3FaceNnieParam, &g_stYolov3FaceSoftwareParam);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: SampleSvpNnieYolov3FaceParamInit failed, ret=%#x\n", s32Ret);
        SAMPLE_PRT("  - Check if system memory is sufficient\n");
        SAMPLE_PRT("  - Check if model input/output dimensions are valid\n");
        goto YOLOV3_FACE_FAIL_1;
    }

    /* 验证初始化后的参数 */
    if (g_stYolov3FaceNnieParam.astSegData[0].astSrc[0].u64VirAddr == 0) {
        SAMPLE_PRT("Error: Input buffer not allocated properly\n");
        goto YOLOV3_FACE_FAIL_2;
    }
    
    if (g_stYolov3FaceSoftwareParam.stDstScore.u64VirAddr == 0 ||
        g_stYolov3FaceSoftwareParam.stDstRoi.u64VirAddr == 0 ||
        g_stYolov3FaceSoftwareParam.stClassRoiNum.u64VirAddr == 0) {
        SAMPLE_PRT("Error: Output buffers not allocated properly\n");
        goto YOLOV3_FACE_FAIL_2;
    }

    /* 打印模型关键信息 */
    SAMPLE_PRT("YOLOv3 Face model.base={ type=%x, frmNum=%u, chnNum=%u, w=%u, h=%u, stride=%u }\n",
        g_stYolov3FaceNnieParam.astSegData[0].astSrc[0].enType,
        g_stYolov3FaceNnieParam.astSegData[0].astSrc[0].u32Num,
        g_stYolov3FaceNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Chn,
        g_stYolov3FaceNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Width,
        g_stYolov3FaceNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Height,
        g_stYolov3FaceNnieParam.astSegData[0].astSrc[0].u32Stride);
    SAMPLE_PRT("YOLOv3 Face model.soft={ class=%u, ori.w=%u, ori.h=%u, bnum=%u, \
        grid0=%ux%u, grid1=%ux%u, grid2=%ux%u, nmsThresh=%u, confThresh=%u, u32MaxRoiNum=%u }\n",
        g_stYolov3FaceSoftwareParam.u32ClassNum,
        g_stYolov3FaceSoftwareParam.u32OriImWidth,
        g_stYolov3FaceSoftwareParam.u32OriImHeight,
        g_stYolov3FaceSoftwareParam.u32BboxNumEachGrid,
        g_stYolov3FaceSoftwareParam.au32GridNumWidth[0], g_stYolov3FaceSoftwareParam.au32GridNumHeight[0],
        g_stYolov3FaceSoftwareParam.au32GridNumWidth[1], g_stYolov3FaceSoftwareParam.au32GridNumHeight[1],
        g_stYolov3FaceSoftwareParam.au32GridNumWidth[2], g_stYolov3FaceSoftwareParam.au32GridNumHeight[2],
        g_stYolov3FaceSoftwareParam.u32NmsThresh,
        g_stYolov3FaceSoftwareParam.u32ConfThresh,
        g_stYolov3FaceSoftwareParam.u32MaxRoiNum);

    /* 验证输入尺寸 */
    HI_U32 expectedWidth = YOLO3_FACE_WIDTH;
    HI_U32 expectedHeight = YOLO3_FACE_HEIGHT;
    HI_U32 actualWidth = g_stYolov3FaceNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Width;
    HI_U32 actualHeight = g_stYolov3FaceNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Height;
    
    if (actualWidth != expectedWidth || actualHeight != expectedHeight) {
        SAMPLE_PRT("Warning: Model input size (%ux%u) differs from expected (%ux%u)\n",
            actualWidth, actualHeight, expectedWidth, expectedHeight);
        SAMPLE_PRT("  - Model will still be used, but performance may vary\n");
    }

    *model = self;
    SAMPLE_PRT("YOLOv3 Face detect init success\n");
    return 0;

YOLOV3_FACE_FAIL_2:
    SAMPLE_PRT("YOLOv3 Face Create - Cleaning up after parameter init failure\n");
    SampleSvpNnieYolov3FaceDeinit(&g_stYolov3FaceNnieParam, &g_stYolov3FaceSoftwareParam, NULL);
    
YOLOV3_FACE_FAIL_1:
    SAMPLE_PRT("YOLOv3 Face Create - Cleaning up after model load failure\n");
    SAMPLE_COMM_SVP_NNIE_UnloadModel(&g_stYolov3FaceModel);
    
YOLOV3_FACE_FAIL_0:
    SAMPLE_PRT("YOLOv3 Face Create - Cleaning up basic resources\n");
    free(self);
    *model = NULL;
    
    SAMPLE_PRT("YOLOv3 Face Create failed\n");
    return HI_FAILURE;
}

/*
 * 销毁改进版YOLOv3人脸检测模型
 * Destroy improved YOLOv3 face detection model
 */
void ImprovedYolo3FaceDestory(SAMPLE_SVP_NNIE_CFG_S *self)
{
    if (self == NULL) {
        SAMPLE_PRT("Warning: Attempting to destroy NULL model pointer\n");
        return;
    }

    SAMPLE_PRT("YOLOv3 Face detect deinit start\n");
    
    /* 确保按正确顺序清理资源 */
    HI_S32 s32Ret = SampleSvpNnieYolov3FaceDeinit(&g_stYolov3FaceNnieParam, &g_stYolov3FaceSoftwareParam, &g_stYolov3FaceModel);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Warning: SampleSvpNnieYolov3FaceDeinit failed, ret=%#x\n", s32Ret);
    }
    
    /* 清理全局模型状态 */
    memset_s(&g_stYolov3FaceNnieParam, sizeof(g_stYolov3FaceNnieParam), 0, sizeof(g_stYolov3FaceNnieParam));
    memset_s(&g_stYolov3FaceSoftwareParam, sizeof(g_stYolov3FaceSoftwareParam), 0, sizeof(g_stYolov3FaceSoftwareParam));
    memset_s(&g_stYolov3FaceModel, sizeof(g_stYolov3FaceModel), 0, sizeof(g_stYolov3FaceModel));
    
    /* 系统退出检查 */
    SAMPLE_COMM_SVP_CheckSysExit();
    
    /* 释放配置结构体内存 */
    free(self);
    
    SAMPLE_PRT("YOLOv3 Face detect deinit success\n");
}

/*
 * 改进版YOLOv3人脸检测推理（直接返回FaceBox结果）
 * Improved YOLOv3 face detection inference (directly returns FaceBox results)
 */
int ImprovedYolo3FaceCalImg(SAMPLE_SVP_NNIE_CFG_S* self,
    const IVE_IMAGE_S *img, FaceBox* faceBoxes, int maxFaceNum, HI_U32* faceNum,
    HI_U32 imgWidth, HI_U32 imgHeight)
{
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = {0};
    SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S stProcSegIdx = {0};
    HI_S32 s32Ret;
    IVE_IMAGE_S rgbImg = {0};
    const IVE_IMAGE_S *pProcessImg = img;
    HI_BOOL bNeedFreeRgbImg = HI_FALSE;

    /* 参数有效性检查 */
    if (self == NULL) {
        SAMPLE_PRT("Error: model parameter cannot be NULL\n");
        return HI_FAILURE;
    }
    
    if (img == NULL) {
        SAMPLE_PRT("Error: input image cannot be NULL\n");
        return HI_FAILURE;
    }
    
    if (faceBoxes == NULL || faceNum == NULL) {
        SAMPLE_PRT("Error: result buffer parameters cannot be NULL\n");
        return HI_FAILURE;
    }

    if (maxFaceNum <= 0) {
        SAMPLE_PRT("Error: invalid result buffer size: %d\n", maxFaceNum);
        return HI_FAILURE;
    }

    /* 检查模型是否已正确初始化 */
    if (g_stYolov3FaceNnieParam.pstModel == NULL) {
        SAMPLE_PRT("Error: YOLOv3 model not properly initialized\n");
        return HI_FAILURE;
    }
    
    if (g_stYolov3FaceNnieParam.astSegData[0].astSrc[0].u64VirAddr == 0) {
        SAMPLE_PRT("Error: YOLOv3 input buffer not allocated\n");
        return HI_FAILURE;
    }

    if (img->u32Width == 0 || img->u32Height == 0) {
        SAMPLE_PRT("Error: Invalid image dimensions: %ux%u\n", img->u32Width, img->u32Height);
        return HI_FAILURE;
    }
    
    if (img->au64VirAddr[0] == 0) {
        SAMPLE_PRT("Error: Invalid image data pointer\n");
        SAMPLE_PRT("  - Image info: %ux%u, type=%d\n", img->u32Width, img->u32Height, img->enType);
        SAMPLE_PRT("  - Physical addresses: 0x%llx, 0x%llx\n", img->au64PhyAddr[0], img->au64PhyAddr[1]);
        SAMPLE_PRT("  - Virtual addresses: 0x%llx, 0x%llx\n", img->au64VirAddr[0], img->au64VirAddr[1]);
        SAMPLE_PRT("  - Strides: %u, %u\n", img->au32Stride[0], img->au32Stride[1]);
        return HI_FAILURE;
    }

    /* 初始化结果 */
    *faceNum = 0;
    memset_s(faceBoxes, maxFaceNum * sizeof(faceBoxes[0]), 0x00, maxFaceNum * sizeof(faceBoxes[0]));

    SAMPLE_PRT("YOLOv3 Face inference start - input: %ux%u, type=%d\n", 
        img->u32Width, img->u32Height, img->enType);

            /* 图像格式处理：如果是YUV格式，转换为BGR格式 */
        if (img->enType == IVE_IMAGE_TYPE_YUV420SP || img->enType == IVE_IMAGE_TYPE_YUV422SP) {
            SAMPLE_PRT("YOLOv3 Face: Converting YUV format (type=%d) to BGR\n", img->enType);
        
        /* 创建一个临时的VIDEO_FRAME_INFO_S结构体用于格式转换 */
        VIDEO_FRAME_INFO_S tmpFrm = {0};
        tmpFrm.stVFrame.u32Width = img->u32Width;
        tmpFrm.stVFrame.u32Height = img->u32Height;
        tmpFrm.stVFrame.u64PhyAddr[0] = img->au64PhyAddr[0];
        tmpFrm.stVFrame.u64VirAddr[0] = img->au64VirAddr[0];
        tmpFrm.stVFrame.u32Stride[0] = img->au32Stride[0];
        tmpFrm.stVFrame.u64PhyAddr[1] = img->au64PhyAddr[1];
        tmpFrm.stVFrame.u64VirAddr[1] = img->au64VirAddr[1];
        tmpFrm.stVFrame.u32Stride[1] = img->au32Stride[1];
        
        if (img->enType == IVE_IMAGE_TYPE_YUV420SP) {
            tmpFrm.stVFrame.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
        } else {
            tmpFrm.stVFrame.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_422;
        }
        
        /* 进行YUV到BGR的转换 */
        s32Ret = LocalFrmToRgbImg(&tmpFrm, &rgbImg);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("Error: YUV to BGR conversion failed, ret=%#x\n", s32Ret);
            SAMPLE_PRT("  - Check if IVE hardware is available\n");
            SAMPLE_PRT("  - Check if image dimensions are valid\n");
            return HI_FAILURE;
        }
        
        pProcessImg = &rgbImg;
        bNeedFreeRgbImg = HI_TRUE;
        SAMPLE_PRT("YOLOv3 Face: YUV to BGR conversion completed successfully\n");
        
    } else if (img->enType == IVE_IMAGE_TYPE_U8C3_PLANAR || img->enType == IVE_IMAGE_TYPE_U8C3_PACKAGE) {
        /* 已经是RGB格式，直接使用 */
        SAMPLE_PRT("YOLOv3 Face: Input is already in RGB format (type=%d)\n", img->enType);
        pProcessImg = img;
        
    } else {
        SAMPLE_PRT("Error: Unsupported image type: %d\n", img->enType);
        SAMPLE_PRT("  - Supported types: YUV420SP(%d), YUV422SP(%d), U8C3_PLANAR(%d), U8C3_PACKAGE(%d)\n",
            IVE_IMAGE_TYPE_YUV420SP, IVE_IMAGE_TYPE_YUV422SP, 
            IVE_IMAGE_TYPE_U8C3_PLANAR, IVE_IMAGE_TYPE_U8C3_PACKAGE);
        return HI_FAILURE;
    }

    /* 如果图像分辨率不是模型输入要求的416x416，则进行缩放 */
    IVE_IMAGE_S resizeImg = {0};
    HI_BOOL bNeedFreeResizeImg = HI_FALSE;

    if (pProcessImg->u32Width != YOLO3_FACE_WIDTH || pProcessImg->u32Height != YOLO3_FACE_HEIGHT) {
        SAMPLE_PRT("YOLOv3 Face: Scaling image from %ux%u to %ux%u\n", 
            pProcessImg->u32Width, pProcessImg->u32Height, YOLO3_FACE_WIDTH, YOLO3_FACE_HEIGHT);

        s32Ret = LocalRgbResize(pProcessImg, &resizeImg, YOLO3_FACE_WIDTH, YOLO3_FACE_HEIGHT);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("Error: LocalRgbResize failed, ret=%#x\n", s32Ret);
            goto CLEANUP_AND_EXIT;
        }
        pProcessImg = &resizeImg;
        bNeedFreeResizeImg = HI_TRUE;
        SAMPLE_PRT("YOLOv3 Face: Image scaling completed successfully\n");
    }

    /* 填充源数据 */
    self->pszPic = NULL;
    stInputDataIdx.u32SegIdx = 0;
    stInputDataIdx.u32NodeIdx = 0;

    s32Ret = FillNnieByImg(self, &g_stYolov3FaceNnieParam, 0, 0, pProcessImg);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: FillNnieByImg failed, ret=%#x\n", s32Ret);
        SAMPLE_PRT("  - Check if image size matches model input requirements\n");
        SAMPLE_PRT("  - Check if image format is supported\n");
        goto CLEANUP_AND_EXIT;
    }

    /* NNIE硬件推理 */
    SAMPLE_PRT("YOLOv3 Face: Starting NNIE forward inference\n");
    stProcSegIdx.u32SegIdx = 0;
    s32Ret = SAMPLE_SVP_NNIE_Forward(&g_stYolov3FaceNnieParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: SAMPLE_SVP_NNIE_Forward failed, ret=%#x\n", s32Ret);
        SAMPLE_PRT("  - Check if NNIE hardware is available\n");
        SAMPLE_PRT("  - Check if model and input data are compatible\n");
        goto CLEANUP_AND_EXIT;
    }
    
    SAMPLE_PRT("YOLOv3 Face: NNIE forward inference completed successfully\n");

    /* 使用官方YOLOv3后处理算法 */
    SAMPLE_PRT("YOLOv3 Face: Starting official YOLOv3 post-processing\n");
    s32Ret = SAMPLE_SVP_NNIE_Yolov3_GetResult(&g_stYolov3FaceNnieParam, &g_stYolov3FaceSoftwareParam);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: SAMPLE_SVP_NNIE_Yolov3_GetResult failed, ret=%#x\n", s32Ret);
        goto CLEANUP_AND_EXIT;
    }
    SAMPLE_PRT("YOLOv3 Face: Official post-processing completed successfully\n");

    /* 转换官方结果到FaceBox格式 */
    SAMPLE_PRT("YOLOv3 Face: Converting results to FaceBox format\n");
    
    // 创建FaceDetectionResult结构体来接收结果
    FaceDetectionResult stFaceResult;
    memset(&stFaceResult, 0, sizeof(FaceDetectionResult));
    
    // 计算缩放因子
    HI_FLOAT f32ScaleX = (HI_FLOAT)imgWidth / (HI_FLOAT)g_stYolov3FaceSoftwareParam.u32OriImWidth;
    HI_FLOAT f32ScaleY = (HI_FLOAT)imgHeight / (HI_FLOAT)g_stYolov3FaceSoftwareParam.u32OriImHeight;
    
    s32Ret = ConvertOfficialYolov3ResultToFaceBox(&g_stYolov3FaceSoftwareParam, &stFaceResult, 
                                                  g_stYolov3FaceSoftwareParam.u32ClassNum, 
                                                  f32ScaleX, f32ScaleY);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: ConvertOfficialYolov3ResultToFaceBox failed\n");
        *faceNum = 0;
        return HI_FAILURE;
    }
    
    // 复制结果到输出参数
    *faceNum = stFaceResult.faceNum;
    for (HI_U32 i = 0; i < stFaceResult.faceNum && i < DETECT_OBJ_MAX; i++) {
        faceBoxes[i].x = stFaceResult.faces[i].x;
        faceBoxes[i].y = stFaceResult.faces[i].y;
        faceBoxes[i].width = stFaceResult.faces[i].width;
        faceBoxes[i].height = stFaceResult.faces[i].height;
        faceBoxes[i].confidence = stFaceResult.faces[i].confidence;
    }
    
    SAMPLE_PRT("YOLOv3 Face: Result conversion completed successfully\n");
    
    /* 验证结果 */
    if (*faceNum > (HI_U32)maxFaceNum) {
        SAMPLE_PRT("Warning: Face count (%u) exceeds buffer size (%d), truncating\n", *faceNum, maxFaceNum);
        *faceNum = maxFaceNum;
    }

    SAMPLE_PRT("Improved YOLOv3 Face inference completed - detected %u faces\n", *faceNum);
    
    /* 打印检测统计信息 */
    if (*faceNum > 0) {
        HI_U32 minConf = 100, maxConf = 0, avgConf = 0;
        for (HI_U32 i = 0; i < *faceNum; i++) {
            HI_U32 conf = faceBoxes[i].confidence;
            if (conf < minConf) minConf = conf;
            if (conf > maxConf) maxConf = conf;
            avgConf += conf;
            
            SAMPLE_PRT("Face %u: pos=(%u,%u) size=%ux%u conf=%u%%\n", 
                i, faceBoxes[i].x, faceBoxes[i].y, 
                faceBoxes[i].width, faceBoxes[i].height, conf);
        }
        avgConf /= *faceNum;
        SAMPLE_PRT("Face detection stats: count=%u, conf_range=%u%%-%u%%, avg_conf=%u%%\n", 
            *faceNum, minConf, maxConf, avgConf);
    } else {
        SAMPLE_PRT("Improved YOLOv3 Face: No faces detected\n");
    }

    /* 清理BGR图像 */
    if (bNeedFreeRgbImg) {
        LocalIveImgDestroy(&rgbImg);
        SAMPLE_PRT("YOLOv3 Face: Cleaned up temporary BGR buffer\n");
    }
    
    /* 清理缩放图像 */
    if (bNeedFreeResizeImg) {
        LocalIveImgDestroy(&resizeImg);
        SAMPLE_PRT("YOLOv3 Face: Cleaned up temporary resized image buffer\n");
    }

    return HI_SUCCESS;

CLEANUP_AND_EXIT:
    /* 统一的错误处理和资源清理 */
    if (bNeedFreeRgbImg) {
        LocalIveImgDestroy(&rgbImg);
        SAMPLE_PRT("YOLOv3 Face: Cleaned up BGR buffer in error path\n");
    }
    
    if (bNeedFreeResizeImg) {
        LocalIveImgDestroy(&resizeImg);
        SAMPLE_PRT("YOLOv3 Face: Cleaned up resized image buffer in error path\n");
    }
    
    return s32Ret;
}

/*
 * YOLOv3专用结果处理函数（改进版本）
 * YOLOv3 dedicated result processing function (improved version)
 */
HI_S32 Yolo3FaceGetResult(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    
    /* 参数有效性检查 */
    SAMPLE_SVP_CHECK_EXPR_RET(pstNnieParam == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstNnieParam can't be NULL!\n");
    SAMPLE_SVP_CHECK_EXPR_RET(pstSoftwareParam == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstSoftwareParam can't be NULL!\n");
    SAMPLE_SVP_CHECK_EXPR_RET(pstNnieParam->pstModel == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstNnieParam->pstModel can't be NULL!\n");
    
    SAMPLE_PRT("YOLOv3 Face: Starting dedicated result processing\n");
    SAMPLE_PRT("  - Model segments: %u\n", pstNnieParam->pstModel->u32NetSegNum);
    SAMPLE_PRT("  - Output blobs: %u\n", pstNnieParam->pstModel->astSeg[0].u16DstNum);
    
    /* 检查模型输出层数量 */
    if (pstNnieParam->pstModel->astSeg[0].u16DstNum < YOLO3_FACE_SCALE_NUM) {
        SAMPLE_PRT("Error: Model has insufficient output blobs for YOLOv3 (%u < %u)\n",
            pstNnieParam->pstModel->astSeg[0].u16DstNum, YOLO3_FACE_SCALE_NUM);
        SAMPLE_PRT("  - Check if this is a valid YOLOv3 model\n");
        SAMPLE_PRT("  - YOLOv3 requires exactly %u output blobs for multi-scale detection\n", YOLO3_FACE_SCALE_NUM);
        return HI_FAILURE;
    }
    
    /*
     * 使用NNIE官方的YOLOv3结果处理函数
     * Use NNIE official YOLOv3 result processing function
     */
    SAMPLE_PRT("YOLOv3 Face: Using official YOLOv3 result processing\n");
    s32Ret = SAMPLE_SVP_NNIE_Yolov3_GetResult(pstNnieParam, pstSoftwareParam);
    
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: SAMPLE_SVP_NNIE_Yolov3_GetResult failed, ret=%#x\n", s32Ret);
        SAMPLE_PRT("  - Check if model format is correct\n");
        SAMPLE_PRT("  - Check if software parameters are properly initialized\n");
        SAMPLE_PRT("  - Check if NNIE hardware is functioning correctly\n");
        return s32Ret;
    }
    
    SAMPLE_PRT("YOLOv3 Face: Official result processing succeeded\n");
    
    /* 结果验证 */
    HI_S32* ps32ClassRoiNum = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stClassRoiNum.u64VirAddr);
    if (ps32ClassRoiNum != NULL) {
        HI_U32 u32TotalDetections = 0;
        HI_U32 u32ClassNum = pstSoftwareParam->stClassRoiNum.unShape.stWhc.u32Width;
        
        for (HI_U32 i = 0; i < u32ClassNum; i++) {
            u32TotalDetections += ps32ClassRoiNum[i];
            if (ps32ClassRoiNum[i] > 0) {
                SAMPLE_PRT("  - Class %u: %d detections\n", i, ps32ClassRoiNum[i]);
            }
        }
        SAMPLE_PRT("YOLOv3 Face: Total detections across all classes: %u\n", u32TotalDetections);
        
        if (u32TotalDetections > pstSoftwareParam->u32MaxRoiNum) {
            SAMPLE_PRT("Warning: Total detections (%u) exceeds max ROI num (%u)\n", 
                u32TotalDetections, pstSoftwareParam->u32MaxRoiNum);
        }
    }
    
    return s32Ret;
}

/*
 * 直接从NNIE输出解析YOLOv3人脸检测结果（仿照YOLO2手部检测方式）
 * Direct YOLOv3 face detection result parsing from NNIE output (similar to YOLO2 hand detection)
 */
static void DirectYolo3FaceFetchRes(SVP_BLOB_S *pstDstScore, SVP_BLOB_S *pstDstRoi, SVP_BLOB_S *pstClassRoiNum,
    FaceBox* faceBoxes, HI_U32* faceNum, HI_U32 imgWidth, HI_U32 imgHeight, int maxFaceNum)
{
    HI_U32 i, j;
    HI_U32 u32RoiNumBias = 0;
    HI_U32 u32ScoreBias, u32BboxBias;
    HI_FLOAT f32Score;
    HI_S32* ps32Score = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstScore->u64VirAddr);
    HI_S32* ps32Roi = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstRoi->u64VirAddr);
    HI_S32* ps32ClassRoiNum = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstClassRoiNum->u64VirAddr);
    HI_U32 u32ClassNum = pstClassRoiNum->unShape.stWhc.u32Width;
    
    *faceNum = 0;
    
    SAMPLE_PRT("=== Direct YOLOv3 Face Result Parsing ===\n");
    SAMPLE_PRT("ClassNum: %u, Target image size: %ux%u\n", u32ClassNum, imgWidth, imgHeight);
    
    /* 计算缩放因子：从模型输入尺寸416x416到目标图像尺寸 */
    HI_FLOAT scaleX = (HI_FLOAT)imgWidth / 416.0f;
    HI_FLOAT scaleY = (HI_FLOAT)imgHeight / 416.0f;
    
    /* 打印ClassRoiNum的原始内容用于调试 */
    SAMPLE_PRT("ClassRoiNum debug - u32ClassNum=%u:\n", u32ClassNum);
    for (HI_U32 k = 0; k < u32ClassNum && k < 10; k++) {
        SAMPLE_PRT("  Class[%u]: %d detections\n", k, ps32ClassRoiNum[k]);
    }
    
    /* 仿照YOLO2手部检测的方式处理结果 */
    if (u32ClassNum >= 2) {
        /* 跳过背景类（类别0），从类别1开始处理 */
        u32RoiNumBias += ps32ClassRoiNum[0];  // 跳过背景类的ROI
        
        for (i = 1; i < u32ClassNum && i < 2; i++) {  // 只处理人脸类别（类别1）
            u32ScoreBias = u32RoiNumBias;
            u32BboxBias = u32RoiNumBias * SAMPLE_SVP_NNIE_COORDI_NUM;
            
            SAMPLE_PRT("Processing class %u with %d detections\n", i, ps32ClassRoiNum[i]);
            
            for (j = 0; j < (HI_U32)ps32ClassRoiNum[i] && *faceNum < (HI_U32)maxFaceNum; j++) {
                f32Score = (HI_FLOAT)ps32Score[u32ScoreBias + j] / SAMPLE_SVP_NNIE_QUANT_BASE;
                
                SAMPLE_PRT("Detection[%u][%u]: raw_score=%d, f32Score=%.3f\n", 
                    i, j, ps32Score[u32ScoreBias + j], f32Score);
                
                /* 使用较低的置信度阈值以提高检测敏感度 */
                if (f32Score >= 0.15f) {
                    /* 获取边界框坐标（模型输出是416x416坐标系） */
                    HI_S32 s32XMin = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM];
                    HI_S32 s32YMin = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + 1];
                    HI_S32 s32XMax = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + 2];
                    HI_S32 s32YMax = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + 3];
                    
                    SAMPLE_PRT("Raw bbox[%u][%u]: (%d,%d,%d,%d)\n", 
                        i, j, s32XMin, s32YMin, s32XMax, s32YMax);
                    
                    /* 基本坐标有效性检查 */
                    if (s32XMax > s32XMin && s32YMax > s32YMin && 
                        s32XMin >= 0 && s32YMin >= 0 &&
                        s32XMax <= 416 && s32YMax <= 416) {
                        
                        /* 缩放到目标图像尺寸 */
                        HI_U32 scaledX = (HI_U32)(s32XMin * scaleX);
                        HI_U32 scaledY = (HI_U32)(s32YMin * scaleY);
                        HI_U32 scaledWidth = (HI_U32)((s32XMax - s32XMin) * scaleX);
                        HI_U32 scaledHeight = (HI_U32)((s32YMax - s32YMin) * scaleY);
                        
                        /* 边界检查和修正 */
                        if (scaledX >= imgWidth) scaledX = imgWidth - 1;
                        if (scaledY >= imgHeight) scaledY = imgHeight - 1;
                        if (scaledX + scaledWidth > imgWidth) {
                            scaledWidth = imgWidth - scaledX;
                        }
                        if (scaledY + scaledHeight > imgHeight) {
                            scaledHeight = imgHeight - scaledY;
                        }
                        
                        /* 人脸尺寸合理性检查 */
                        if (scaledWidth >= 15 && scaledHeight >= 15 && 
                            scaledWidth <= 600 && scaledHeight <= 600) {
                            
                            faceBoxes[*faceNum].x = scaledX;
                            faceBoxes[*faceNum].y = scaledY;
                            faceBoxes[*faceNum].width = scaledWidth;
                            faceBoxes[*faceNum].height = scaledHeight;
                            faceBoxes[*faceNum].confidence = (HI_U32)(f32Score * 100);
                            
                            SAMPLE_PRT("Added face %u: (%u,%u,%u,%u) conf=%u%% (raw_score=%.3f)\n", 
                                *faceNum, scaledX, scaledY, scaledWidth, scaledHeight, 
                                faceBoxes[*faceNum].confidence, f32Score);
                            (*faceNum)++;
                        } else {
                            SAMPLE_PRT("Face size rejected: %ux%u (too small/large)\n", scaledWidth, scaledHeight);
                        }
                    } else {
                        SAMPLE_PRT("Invalid bbox coordinates: (%d,%d,%d,%d)\n", s32XMin, s32YMin, s32XMax, s32YMax);
                    }
                } else {
                    SAMPLE_PRT("Low confidence detection rejected: %.3f < 0.15\n", f32Score);
                }
            }
            u32RoiNumBias += ps32ClassRoiNum[i];
        }
    } else {
        SAMPLE_PRT("Warning: ClassNum=%u is less than expected (should be >=2)\n", u32ClassNum);
    }
    
    SAMPLE_PRT("Direct YOLOv3 Face parsing completed: %u faces detected\n", *faceNum);
}

/*
 * 转换官方YOLOv3检测结果到FaceBox格式
 * Convert official YOLOv3 detection results to FaceBox format
 */
static HI_S32 ConvertOfficialYolov3ResultToFaceBox(SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam,
    FaceDetectionResult *pstFaceResult, HI_U32 u32ClassNum, HI_FLOAT f32ScaleX, HI_FLOAT f32ScaleY)
{
    HI_S32 *ps32ClassRoiNum = NULL;
    HI_S32 *ps32DstRoi = NULL;
    HI_S32 *ps32DstScore = NULL;
    HI_U32 u32FaceRoiNum = 0;
    HI_U32 i = 0;
    HI_S32 s32XMin, s32YMin, s32XMax, s32YMax;
    HI_U32 u32Width, u32Height;
    HI_S32 s32Score;

    // 获取ClassRoiNum指针
    ps32ClassRoiNum = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stClassRoiNum.u64VirAddr);
    ps32DstRoi = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stDstRoi.u64VirAddr);
    ps32DstScore = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stDstScore.u64VirAddr);

    // 调试信息
    SAMPLE_PRT("=== YOLOv3 ClassRoiNum Debug Info ===\n");
    SAMPLE_PRT("ClassRoiNum PhyAddr: 0x%llx\n", pstSoftwareParam->stClassRoiNum.u64PhyAddr);
    SAMPLE_PRT("ClassRoiNum VirAddr: 0x%llx\n", pstSoftwareParam->stClassRoiNum.u64VirAddr);
    SAMPLE_PRT("ClassRoiNum Stride: %u\n", pstSoftwareParam->stClassRoiNum.u32Stride);
    SAMPLE_PRT("ClassRoiNum Shape.Width: %u\n", pstSoftwareParam->stClassRoiNum.unShape.stWhc.u32Width);
    SAMPLE_PRT("ClassRoiNum Type: %u\n", pstSoftwareParam->stClassRoiNum.enType);

    // 打印原始字节数据用于调试
    HI_U8 *pu8RawData = (HI_U8 *)ps32ClassRoiNum;
    SAMPLE_PRT("Raw ClassRoiNum bytes (first 16): ");
    for (i = 0; i < 16; i++) {
        SAMPLE_PRT("%02x ", pu8RawData[i]);
    }
    SAMPLE_PRT("\n");

    // 修复：使用1-based索引读取ClassRoiNum
    SAMPLE_PRT("=== Fixed YOLOv3 ClassRoiNum Parsing (1-based indexing) ===\n");
    
    // 对于单类别人脸检测模型，类别索引为1（不是0）
    if (u32ClassNum == 1) {
        u32FaceRoiNum = ps32ClassRoiNum[1];  // 使用索引1而不是0
        SAMPLE_PRT("Face class detections (ClassRoiNum[1]): %u\n", u32FaceRoiNum);
    } else {
        // 多类别情况，遍历所有类别
        for (i = 1; i <= u32ClassNum; i++) {
            SAMPLE_PRT("Class %u detections (ClassRoiNum[%u]): %u\n", i, i, ps32ClassRoiNum[i]);
            u32FaceRoiNum += ps32ClassRoiNum[i];
        }
    }

    SAMPLE_PRT("Total valid detections: %u\n", u32FaceRoiNum);
    SAMPLE_PRT("================================================\n");

    // 验证检测框数量
    if (u32FaceRoiNum == 0) {
        SAMPLE_PRT("无有效检测框：ROI数量 = 0\n");
        pstFaceResult->faceNum = 0;
        SAMPLE_PRT("Improved YOLOv3 Face: Converted 0 valid face detections\n");
        return HI_SUCCESS;
    }

    if (u32FaceRoiNum > FACE_DETECT_MAX_NUM) {
        SAMPLE_PRT("检测框数量过多，限制为 %d\n", FACE_DETECT_MAX_NUM);
        u32FaceRoiNum = FACE_DETECT_MAX_NUM;
    }

    SAMPLE_PRT("YOLOv3 Face Result conversion: ClassNum=%u, scale=(%.3f,%.3f)\n", u32ClassNum, f32ScaleX, f32ScaleY);

    // 转换检测结果 - 修复连续访问逻辑
    HI_U32 u32ValidCount = 0;
    
    for (i = 0; i < u32FaceRoiNum && u32ValidCount < FACE_DETECT_MAX_NUM; i++) {
        // 连续读取边界框坐标 (x1, y1, x2, y2) - 官方YOLOv3按类别连续存储
        s32XMin = ps32DstRoi[i * 4 + 0];
        s32YMin = ps32DstRoi[i * 4 + 1];
        s32XMax = ps32DstRoi[i * 4 + 2];
        s32YMax = ps32DstRoi[i * 4 + 3];

        // 连续读取置信度分数
        s32Score = ps32DstScore[i];

        // 计算宽度和高度
        u32Width = (s32XMax > s32XMin) ? (s32XMax - s32XMin) : 0;
        u32Height = (s32YMax > s32YMin) ? (s32YMax - s32YMin) : 0;

        SAMPLE_PRT("检测框 %u: 原始坐标=(%d,%d,%d,%d), 尺寸=%ux%u, 原始分数=%d\n", 
            i, s32XMin, s32YMin, s32XMax, s32YMax, u32Width, u32Height, s32Score);

        // 验证边界框的有效性 - 放宽条件便于调试
        if (u32Width < 5 || u32Height < 5 || u32Width > 500 || u32Height > 500) {
            SAMPLE_PRT("跳过无效检测框 %u: size=%ux%u, score=%d\n", i, u32Width, u32Height, s32Score);
            continue;
        }

        // 验证坐标范围
        if (s32XMin < 0 || s32YMin < 0 || s32XMax <= s32XMin || s32YMax <= s32YMin) {
            SAMPLE_PRT("跳过坐标异常检测框 %u: (%d,%d,%d,%d)\n", i, s32XMin, s32YMin, s32XMax, s32YMax);
            continue;
        }

        // 应用缩放因子
        pstFaceResult->faces[u32ValidCount].x = (HI_U32)(s32XMin * f32ScaleX);
        pstFaceResult->faces[u32ValidCount].y = (HI_U32)(s32YMin * f32ScaleY);
        pstFaceResult->faces[u32ValidCount].width = (HI_U32)(u32Width * f32ScaleX);
        pstFaceResult->faces[u32ValidCount].height = (HI_U32)(u32Height * f32ScaleY);

        // 转换分数到百分比
        pstFaceResult->faces[u32ValidCount].confidence = (HI_U32)((s32Score * 100) / SAMPLE_SVP_NNIE_QUANT_BASE);

        SAMPLE_PRT("有效检测框 %u->%u: (%u,%u,%ux%u), score=%u%%\n", i, u32ValidCount,
            pstFaceResult->faces[u32ValidCount].x, pstFaceResult->faces[u32ValidCount].y,
            pstFaceResult->faces[u32ValidCount].width, pstFaceResult->faces[u32ValidCount].height,
            pstFaceResult->faces[u32ValidCount].confidence);
            
        u32ValidCount++;
    }
    
    // 更新实际有效的检测框数量
    pstFaceResult->faceNum = u32ValidCount;

    SAMPLE_PRT("Improved YOLOv3 Face: Converted %u valid face detections\n", u32FaceRoiNum);
    return HI_SUCCESS;
}

/*
 * YOLOv3多尺度结果合并函数（改进版本）
 * YOLOv3 multi-scale result fusion function (improved version)
 */
void Yolo3FaceFetchResultsMultiScale(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam,
    DetectObjInfo resBuf[], int resSize, int* resLen)
{
    HI_U32 i, j;
    HI_U32 u32RoiNumBias = 0;
    HI_U32 u32ScoreBias;
    HI_U32 u32BboxBias;
    HI_FLOAT f32Score;
    HI_S32* ps32Score = NULL;
    HI_S32* ps32Roi = NULL;
    HI_S32* ps32ClassRoiNum = NULL;
    HI_U32 u32ClassNum = 0;
    int resId = 0;

    /* 参数有效性检查 */
    if (pstSoftwareParam == NULL || resBuf == NULL || resLen == NULL) {
        SAMPLE_PRT("Error: Invalid input parameters for result fetching\n");
        if (resLen != NULL) *resLen = 0;
        return;
    }

    /* 初始化结果 */
    *resLen = 0;
    if (resSize <= 0) {
        SAMPLE_PRT("Error: Invalid result buffer size: %d\n", resSize);
        return;
    }
    
    memset_s(resBuf, resSize * sizeof(resBuf[0]), 0x00, resSize * sizeof(resBuf[0]));

    /* 获取结果数据指针并验证 */
    if (pstSoftwareParam->stDstScore.u64VirAddr == 0 ||
        pstSoftwareParam->stDstRoi.u64VirAddr == 0 ||
        pstSoftwareParam->stClassRoiNum.u64VirAddr == 0) {
        SAMPLE_PRT("Error: Invalid result data - uninitialized addresses\n");
        return;
    }
    
    ps32Score = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stDstScore.u64VirAddr);
    ps32Roi = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stDstRoi.u64VirAddr);
    ps32ClassRoiNum = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stClassRoiNum.u64VirAddr);
    u32ClassNum = pstSoftwareParam->stClassRoiNum.unShape.stWhc.u32Width;

    if (ps32Score == NULL || ps32Roi == NULL || ps32ClassRoiNum == NULL) {
        SAMPLE_PRT("Error: Failed to convert result data pointers\n");
        return;
    }

    SAMPLE_PRT("YOLOv3 Face MultiScale: Processing %u classes\n", u32ClassNum);
    if (u32ClassNum < 1 || u32ClassNum > 10) {  /* 调整为支持1个类别（只有人脸类） */
        SAMPLE_PRT("Error: Invalid class number %u (expected 1-10)\n", u32ClassNum);
        return;
    }

    /* 验证ClassRoiNum数组数据的合理性 */
    HI_U32 u32TotalRoiCount = 0;
    for (HI_U32 k = 0; k < u32ClassNum; k++) {
        HI_S32 s32ClassRoi = ps32ClassRoiNum[k];
        if (s32ClassRoi < 0 || s32ClassRoi > (HI_S32)pstSoftwareParam->u32MaxRoiNum) {
            SAMPLE_PRT("Error: Invalid ROI count for class %u: %d (max=%u)\n", 
                k, s32ClassRoi, pstSoftwareParam->u32MaxRoiNum);
            *resLen = 0;
            return;
        }
        u32TotalRoiCount += s32ClassRoi;
        SAMPLE_PRT("YOLOv3 Face MultiScale: Class %u has %d ROIs\n", k, s32ClassRoi);
    }

    if (u32TotalRoiCount > pstSoftwareParam->u32MaxRoiNum * u32ClassNum) {
        SAMPLE_PRT("Error: Total ROI count %u exceeds reasonable limit %u\n", 
            u32TotalRoiCount, pstSoftwareParam->u32MaxRoiNum * u32ClassNum);
        *resLen = 0;
        return;
    }

    /* 没有背景类时，直接从类别0开始处理（人脸类） */
    u32RoiNumBias = 0;

    /* 处理人脸类别（从类别0开始，因为没有背景类） */
    for (i = 0; i < u32ClassNum && i < 1; i++) {  /* 限制只处理人脸类别 */
        HI_S32 s32ClassRoiNum = ps32ClassRoiNum[i];
        
        if (s32ClassRoiNum <= 0) {
            SAMPLE_PRT("YOLOv3 Face MultiScale: Class %u has no detections\n", i);
            continue;
        }
        
        /* 额外的安全检查 */
        if (s32ClassRoiNum > (HI_S32)pstSoftwareParam->u32MaxRoiNum) {
            SAMPLE_PRT("Error: Class %u ROI count %d exceeds max %u - data corruption detected\n", 
                i, s32ClassRoiNum, pstSoftwareParam->u32MaxRoiNum);
            break;
        }
        
        u32ScoreBias = u32RoiNumBias;
        u32BboxBias = u32RoiNumBias * SAMPLE_SVP_NNIE_COORDI_NUM;
        
        SAMPLE_PRT("YOLOv3 Face MultiScale: Class %u has %d candidates (scoreBias=%u, bboxBias=%u)\n", 
            i, s32ClassRoiNum, u32ScoreBias, u32BboxBias);
        
        /* 验证起始索引的合理性 */
        if (u32ScoreBias >= pstSoftwareParam->stDstScore.unShape.stWhc.u32Width ||
            u32BboxBias >= pstSoftwareParam->stDstRoi.unShape.stWhc.u32Width) {
            SAMPLE_PRT("Error: Starting index out of bounds (scoreBias=%u/%u, bboxBias=%u/%u)\n",
                u32ScoreBias, pstSoftwareParam->stDstScore.unShape.stWhc.u32Width,
                u32BboxBias, pstSoftwareParam->stDstRoi.unShape.stWhc.u32Width);
            break;
        }
        
        for (j = 0; j < (HI_U32)s32ClassRoiNum && resId < resSize && j < pstSoftwareParam->u32MaxRoiNum; j++) {
            /* 严格的数组边界检查 */
            HI_U32 scoreIdx = u32ScoreBias + j;
            HI_U32 bboxIdx = u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM;
            
            if (scoreIdx >= pstSoftwareParam->stDstScore.unShape.stWhc.u32Width ||
                bboxIdx + 3 >= pstSoftwareParam->stDstRoi.unShape.stWhc.u32Width) {
                SAMPLE_PRT("Error: Index out of bounds at j=%u, scoreIdx=%u/%u, bboxIdx=%u/%u - stopping\n",
                    j, scoreIdx, pstSoftwareParam->stDstScore.unShape.stWhc.u32Width,
                    bboxIdx + 3, pstSoftwareParam->stDstRoi.unShape.stWhc.u32Width);
                break;
            }
            
            f32Score = (HI_FLOAT)ps32Score[scoreIdx] / SAMPLE_SVP_NNIE_QUANT_BASE;
            
            /* 置信度范围合理性检查 */
            if (f32Score < 0.0f || f32Score > 1.0f) {
                SAMPLE_PRT("Warning: Invalid score %.3f at scoreIdx=%u - data corruption\n", f32Score, scoreIdx);
                continue;
            }
            
            /* 使用统一的置信度阈值进行过滤 */
            if (f32Score < YOLO3_FACE_CONF_THRESH) {
                continue;
            }
            
            /* 设置检测结果 */
            resBuf[resId].cls = 1; /* 人脸类别 */
            resBuf[resId].score = f32Score;

            RectBox *box = &resBuf[resId].box;
            box->xmin = ps32Roi[bboxIdx];
            box->ymin = ps32Roi[bboxIdx + 1];
            box->xmax = ps32Roi[bboxIdx + 2];
            box->ymax = ps32Roi[bboxIdx + 3];
            
            /* 坐标有效性检查和修正 */
            if (box->xmin >= box->xmax || box->ymin >= box->ymax || 
                box->xmin < 0 || box->ymin < 0 ||
                box->xmax <= 0 || box->ymax <= 0) {
                SAMPLE_PRT("YOLOv3 Face MultiScale: Invalid coordinates {%d, %d, %d, %d}, score=%.3f - skipping\n",
                    box->xmin, box->ymin, box->xmax, box->ymax, f32Score);
                continue;
            }
            
            /* 限制坐标范围到图像边界内 */
            if (box->xmin < 0) box->xmin = 0;
            if (box->ymin < 0) box->ymin = 0;
            if (box->xmax > (HI_S32)pstSoftwareParam->u32OriImWidth) 
                box->xmax = (HI_S32)pstSoftwareParam->u32OriImWidth;
            if (box->ymax > (HI_S32)pstSoftwareParam->u32OriImHeight) 
                box->ymax = (HI_S32)pstSoftwareParam->u32OriImHeight;
            
            /* 验证修正后的坐标 */
            if (box->xmin >= box->xmax || box->ymin >= box->ymax) {
                SAMPLE_PRT("YOLOv3 Face MultiScale: Invalid coordinates after correction - skipping\n");
                continue;
            }
            
            SAMPLE_PRT("YOLOv3 Face MultiScale: Valid detection [%d] {%d, %d, %d, %d}, score=%.3f\n",
                resId, box->xmin, box->ymin, box->xmax, box->ymax, f32Score);
            resId++;
        }
        u32RoiNumBias += s32ClassRoiNum;
    }

    *resLen = resId;
    SAMPLE_PRT("YOLOv3 Face MultiScale: Successfully extracted %d valid face detections\n", resId);
    
    if (resId == 0) {
        SAMPLE_PRT("YOLOv3 Face MultiScale: No valid detections found (threshold=%.3f)\n", YOLO3_FACE_CONF_THRESH);
    } else if (resId >= resSize) {
        SAMPLE_PRT("Warning: Result buffer full (%d/%d), some detections may be lost\n", resId, resSize);
    }
}

static int LocalRgbResize(const IVE_IMAGE_S* srcImg, IVE_IMAGE_S* dstImg,
    HI_U32 dstWidth, HI_U32 dstHeight)
{
    if (srcImg == NULL || dstImg == NULL) {
        SAMPLE_PRT("Error: Invalid parameter for LocalRgbResize\n");
        return HI_FAILURE;
    }

    /* 如果尺寸已匹配，直接返回成功，调用者可跳过拷贝 */
    if (srcImg->u32Width == dstWidth && srcImg->u32Height == dstHeight) {
        return HI_SUCCESS;
    }

    IVE_RESIZE_CTRL_S stResizeCtrl = {0};
    IVE_HANDLE hIveHandle;
    HI_BOOL bFinish = HI_FALSE;
    HI_S32 s32Ret;

    /* 设置线性缩放参数 */
    stResizeCtrl.enMode = IVE_RESIZE_MODE_LINEAR;
    stResizeCtrl.u16Num = 1; /* 单张图像 */

    /* IVE缩放每张图需49字节表，这里按官方示例分配 */
    const HI_U32 u32CtrlMemSize = 49 * stResizeCtrl.u16Num; /* 49: 每张图的系数表字节数 */
    s32Ret = SAMPLE_COMM_SVP_MallocMem("IVE_RESIZE_CTRL", NULL,
        &stResizeCtrl.stMem.u64PhyAddr,
        (HI_VOID**)&stResizeCtrl.stMem.u64VirAddr,
        u32CtrlMemSize);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: Malloc mem for resize ctrl failed, ret=%#x\n", s32Ret);
        return s32Ret;
    }
    stResizeCtrl.stMem.u32Size = u32CtrlMemSize;

    /* 创建目标图像缓存 */
    s32Ret = LocalIveImgCreate(dstImg, srcImg->enType, dstWidth, dstHeight);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: LocalIveImgCreate(dst=%ux%u) failed, ret=%#x\n",
            dstWidth, dstHeight, s32Ret);
        SAMPLE_SVP_MMZ_FREE(stResizeCtrl.stMem.u64PhyAddr, stResizeCtrl.stMem.u64VirAddr);
        return s32Ret;
    }

    /* 执行缩放任务 */
    s32Ret = HI_MPI_IVE_Resize(&hIveHandle, (IVE_IMAGE_S*)srcImg, dstImg, &stResizeCtrl, HI_TRUE);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: HI_MPI_IVE_Resize failed, ret=%#x\n", s32Ret);
        LocalIveImgDestroy(dstImg);
        SAMPLE_SVP_MMZ_FREE(stResizeCtrl.stMem.u64PhyAddr, stResizeCtrl.stMem.u64VirAddr);
        return s32Ret;
    }

    /* 等待完成 */
    s32Ret = HI_MPI_IVE_Query(hIveHandle, &bFinish, HI_TRUE);
    if (s32Ret != HI_SUCCESS || bFinish == HI_FALSE) {
        SAMPLE_PRT("Error: HI_MPI_IVE_Query failed, ret=%#x, finish=%d\n", s32Ret, bFinish);
        LocalIveImgDestroy(dstImg);
        SAMPLE_SVP_MMZ_FREE(stResizeCtrl.stMem.u64PhyAddr, stResizeCtrl.stMem.u64VirAddr);
        return (s32Ret == HI_SUCCESS) ? HI_FAILURE : s32Ret;
    }

    /* 释放系数内存 */
    SAMPLE_SVP_MMZ_FREE(stResizeCtrl.stMem.u64PhyAddr, stResizeCtrl.stMem.u64VirAddr);
    return HI_SUCCESS;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
