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
#include "media_ai.h"
#include "ai_infer_process.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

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
#define POSE_AVERAGE_NUM   27


/* Definition of the IVE_IMAGE_S. */
typedef struct hiIVE_IMAGE_S2 {
    HI_U64 au64PhyAddr[34];   /* RW;The physical address of the image */
    HI_U64 au64VirAddr[34];   /* RW;The virtual address of the image */
    HI_U32 au32Stride[34];    /* RW;The stride of the image */
    HI_U32 u32Width;         /* RW;The width of the image */
    HI_U32 u32Height;        /* RW;The height of the image */
    IVE_IMAGE_TYPE_E enType; /* RW;The type of the image */
} IVE_IMAGE_S2;

/*
 * CNN 参数
 * CNN parameter
 */
static SAMPLE_SVP_NNIE_MODEL_S g_stCnnModel = {0};
static SAMPLE_SVP_NNIE_PARAM_S g_stCnnNnieParam = {0};
static SAMPLE_SVP_NNIE_CNN_SOFTWARE_PARAM_S g_stCnnSoftwareParam = {0};

/*
 * YOLOPose 参数
 * YOLOPose parameter
 */
static SAMPLE_SVP_NNIE_MODEL_S g_stYOLOPoseModel = {0};
static SAMPLE_SVP_NNIE_PARAM_S g_stYOLOPoseNnieParam = {0};
static SAMPLE_SVP_NNIE_YOLOV8POSE_SOFTWARE_PARAM_S g_stYOLOPoseSoftwareParam = {0};

/*
* Pose3D 参数
* Pose3D parameter
*/
static SAMPLE_SVP_NNIE_MODEL_S g_stPose3DModel = {0};
static SAMPLE_SVP_NNIE_PARAM_S g_stPose3DNnieParam = {0};
static SAMPLE_SVP_NNIE_POSE3D_SOFTWARE_PARAM_S g_stPose3DSoftwareParam = {0};

static HI_U64 KeyPoints_u64PhyAddr = 0;
static HI_U8* KeyPoints_pu8VirAddr = NULL;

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

static HI_S32 FillNnieByImg2(SAMPLE_SVP_NNIE_CFG_S* pstNnieCfg,
    SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, int segId, int nodeId, const IVE_IMAGE_S2 *img)
{
    HI_U32 i;
    HI_U32 j;
    HI_U32 n;
    HI_U32 u32Height = 0;
    HI_U32 u32Width = 0;
    HI_U32 u32Chn = 0;
    HI_U32 u32Stride = 0;
    HI_U32 u32VarSize;
    HI_S32 *ps32PicAddr = NULL;


    /*
     * 获取数据大小
     * Get data size
     */
    u32VarSize = sizeof(HI_S32);

    /*
     * 填充源数据
     * Fill src data
     */
    u32Height = pstNnieParam->astSegData[segId].astSrc[nodeId].unShape.stWhc.u32Height;
    u32Width = pstNnieParam->astSegData[segId].astSrc[nodeId].unShape.stWhc.u32Width;
    u32Chn = pstNnieParam->astSegData[segId].astSrc[nodeId].unShape.stWhc.u32Chn;
    u32Stride = pstNnieParam->astSegData[segId].astSrc[nodeId].u32Stride;
    ps32PicAddr = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32,
        pstNnieParam->astSegData[segId].astSrc[nodeId].u64VirAddr);
    for (n = 0; n < pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num; n++) {
        for (i = 0; i < u32Chn; i++) {
            const int32_t *srcData = (const int32_t*)(uintptr_t)img->au64VirAddr[i];
            HI_ASSERT(srcData);
            for (j = 0; j < u32Height; j++) {
                if (memcpy_s(ps32PicAddr, u32Width * u32VarSize, srcData, u32Width * u32VarSize) != EOK) {
                    HI_ASSERT(0);
                }
                ps32PicAddr += u32Stride / 4;
                // if (i == 21)
                //     SAMPLE_PRT("What's this data?: %d %d\n", *(ps32PicAddr-8), *(ps32PicAddr-4));
                srcData += img->au32Stride[i];
            }
        }
    }

    SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[segId].astSrc[nodeId].u64PhyAddr,
        SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID, pstNnieParam->astSegData[segId].astSrc[nodeId].u64VirAddr),
        pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num*u32Chn*u32Height*u32Stride);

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

    // SAMPLE_PRT("pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].u32DstNum? %d\n", pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].u32DstNum);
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
    // for (i = 0; i < 17; i++) {
    //     SAMPLE_PRT("Input: %d %d\n",*((int32_t*)(uintptr_t)(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astSrc->u64VirAddr)+2*i*4*POSE_AVERAGE_NUM)/4096,
    //         *((int32_t*)(uintptr_t)(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astSrc->u64VirAddr)+(2*i+1)*4*POSE_AVERAGE_NUM)/4096);
    // }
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

static HI_S32 SvpNnieYOLOPoseSoftwareParaInit(SAMPLE_SVP_NNIE_CFG_S* pstNnieCfg,
SAMPLE_SVP_NNIE_PARAM_S *pstYOLOPosePara, SAMPLE_SVP_NNIE_YOLOV8POSE_SOFTWARE_PARAM_S* pstYOLOPoseSoftWarePara)
{
    HI_U32 u32TotalSize = 0;
    HI_U32 u32BboxNum;
    HI_U32 u32KeypointNum;
    HI_U32 u32DstRoiSize;
    HI_U32 u32DstScoreSize;
    HI_U32 u32DstKeypointSize;
    HI_U32 u32TmpBufTotalSize;

    HI_U64 u64PhyAddr = 0;
    HI_U8* pu8VirAddr = NULL;
    HI_S32 s32Ret;

    pstYOLOPoseSoftWarePara->u32OriImHeight = pstYOLOPosePara->astSegData[0].astSrc[0].unShape.stWhc.u32Height;
    pstYOLOPoseSoftWarePara->u32OriImWidth = pstYOLOPosePara->astSegData[0].astSrc[0].unShape.stWhc.u32Width;
    pstYOLOPoseSoftWarePara->u32KeypointNum = 17*3;
    pstYOLOPoseSoftWarePara->u32GridNumHeight[0] = 48;
    pstYOLOPoseSoftWarePara->u32GridNumWidth[0] = 80;
    pstYOLOPoseSoftWarePara->u32GridNumHeight[1] = 24;
    pstYOLOPoseSoftWarePara->u32GridNumWidth[1] = 40;
    pstYOLOPoseSoftWarePara->u32GridNumHeight[2] = 12;
    pstYOLOPoseSoftWarePara->u32GridNumWidth[2] = 20;
    pstYOLOPoseSoftWarePara->u32NmsThresh = (HI_U32)(0.7f*SAMPLE_SVP_NNIE_QUANT_BASE);
    pstYOLOPoseSoftWarePara->u32ConfThresh = (HI_U32)(0.4f*SAMPLE_SVP_NNIE_QUANT_BASE);
    pstYOLOPoseSoftWarePara->u32MaxRoiNum = 1;

    /* Malloc assist buffer memory */
    u32KeypointNum = pstYOLOPoseSoftWarePara->u32KeypointNum;
    u32BboxNum = pstYOLOPoseSoftWarePara->u32MaxRoiNum;
    u32TmpBufTotalSize = SVP_NNIE_YOLOv8POSE_GetResultTmpBuf(pstYOLOPosePara, pstYOLOPoseSoftWarePara);
    u32DstRoiSize = SAMPLE_SVP_NNIE_ALIGN16(u32BboxNum * sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
    u32DstScoreSize = SAMPLE_SVP_NNIE_ALIGN16(u32BboxNum * sizeof(HI_U32));
    u32DstKeypointSize = SAMPLE_SVP_NNIE_ALIGN16(u32BboxNum * u32KeypointNum * sizeof(HI_U32));
    u32TotalSize = u32TotalSize + u32DstRoiSize + u32DstScoreSize + u32DstKeypointSize + u32TmpBufTotalSize;
    s32Ret = SAMPLE_COMM_SVP_MallocCached("SAMPLE_YOLOV8POSE_INIT", NULL, (HI_U64*)&u64PhyAddr,
        (void**)&pu8VirAddr, u32TotalSize);
    SAMPLE_SVP_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,Malloc memory failed!\n");
    memset_s(pu8VirAddr, u32TotalSize, 0, u32TotalSize);
    SAMPLE_COMM_SVP_FlushCache(u64PhyAddr, (void*)pu8VirAddr, u32TotalSize);

    /* set each tmp buffer addr */
    pstYOLOPoseSoftWarePara->stGetResultTmpBuf.u64PhyAddr = u64PhyAddr;
    pstYOLOPoseSoftWarePara->stGetResultTmpBuf.u64VirAddr = (HI_U64)((HI_UL)pu8VirAddr);

    /*
     * 设置结果blob
     * Set result blob
     */
    pstYOLOPoseSoftWarePara->stDstRoi.enType = SVP_BLOB_TYPE_S32;
    pstYOLOPoseSoftWarePara->stDstRoi.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize;
    pstYOLOPoseSoftWarePara->stDstRoi.u64VirAddr = (HI_U64)((HI_UL)pu8VirAddr + u32TmpBufTotalSize);
    pstYOLOPoseSoftWarePara->stDstRoi.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32BboxNum * sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
    pstYOLOPoseSoftWarePara->stDstRoi.u32Num = 1;
    pstYOLOPoseSoftWarePara->stDstRoi.unShape.stWhc.u32Chn = 1;
    pstYOLOPoseSoftWarePara->stDstRoi.unShape.stWhc.u32Height = 1;
    pstYOLOPoseSoftWarePara->stDstRoi.unShape.stWhc.u32Width = u32BboxNum * SAMPLE_SVP_NNIE_COORDI_NUM;

    pstYOLOPoseSoftWarePara->stDstScore.enType = SVP_BLOB_TYPE_S32;
    pstYOLOPoseSoftWarePara->stDstScore.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize;
    pstYOLOPoseSoftWarePara->stDstScore.u64VirAddr = (HI_U64)((HI_UL)pu8VirAddr + u32TmpBufTotalSize + u32DstRoiSize);
    pstYOLOPoseSoftWarePara->stDstScore.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32BboxNum * sizeof(HI_U32));
    pstYOLOPoseSoftWarePara->stDstScore.u32Num = 1;
    pstYOLOPoseSoftWarePara->stDstScore.unShape.stWhc.u32Chn = 1;
    pstYOLOPoseSoftWarePara->stDstScore.unShape.stWhc.u32Height = 1;
    pstYOLOPoseSoftWarePara->stDstScore.unShape.stWhc.u32Width = u32BboxNum;

    pstYOLOPoseSoftWarePara->stDstKeypoint.enType = SVP_BLOB_TYPE_S32;
    pstYOLOPoseSoftWarePara->stDstKeypoint.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize;
    pstYOLOPoseSoftWarePara->stDstKeypoint.u64VirAddr = (HI_U64)((HI_UL)pu8VirAddr + u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize);
    pstYOLOPoseSoftWarePara->stDstKeypoint.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32BboxNum * u32KeypointNum * sizeof(HI_U32));
    pstYOLOPoseSoftWarePara->stDstKeypoint.u32Num = 1;
    pstYOLOPoseSoftWarePara->stDstKeypoint.unShape.stWhc.u32Chn = 1;
    pstYOLOPoseSoftWarePara->stDstKeypoint.unShape.stWhc.u32Height = 1;
    pstYOLOPoseSoftWarePara->stDstKeypoint.unShape.stWhc.u32Width = u32BboxNum * u32KeypointNum;

    return s32Ret;
}

static HI_S32 SvpNnieYOLOv8PoseSoftwareDeinit(SAMPLE_SVP_NNIE_YOLOV8POSE_SOFTWARE_PARAM_S* pstSoftWareParam)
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
        pstSoftWareParam->stDstKeypoint.u64PhyAddr = 0;
        pstSoftWareParam->stDstKeypoint.u64VirAddr = 0;
    }
    return s32Ret;
}

static HI_S32 SvpNnieYOLOPoseDeinit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV8POSE_SOFTWARE_PARAM_S* pstSoftWareParam, SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel)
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
        s32Ret = SvpNnieYOLOv8PoseSoftwareDeinit(pstSoftWareParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SvpNnieYOLOv8PoseSoftwareDeinit failed!\n");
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

static HI_S32 SvpNnieYOLOPoseParamInit(SAMPLE_SVP_NNIE_CFG_S* pstNnieCfg,
SAMPLE_SVP_NNIE_PARAM_S *pstYOLOPosePara, SAMPLE_SVP_NNIE_YOLOV8POSE_SOFTWARE_PARAM_S* pstYOLOPoseSoftWarePara)
{
    HI_S32 s32Ret;
    /*
     * 初始化hardware参数
     * Init hardware param
     */
    s32Ret = SAMPLE_COMM_SVP_NNIE_ParamInit(pstNnieCfg, pstYOLOPosePara);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SVP_NNIE_ParamInit failed!\n", s32Ret);

    /*
     * 初始化software参数
     * Init software param
     */
    if (pstYOLOPoseSoftWarePara != NULL) {
        s32Ret = SvpNnieYOLOPoseSoftwareParaInit(pstNnieCfg, pstYOLOPosePara, pstYOLOPoseSoftWarePara);
        SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error(%#x),SvpNnieYOLOPoseSoftwareParaInit failed!\n", s32Ret);
    }

    return s32Ret;
    INIT_FAIL_0:
        s32Ret = SvpNnieYOLOPoseDeinit(pstYOLOPosePara, pstYOLOPoseSoftWarePara, NULL);
    SAMPLE_SVP_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SvpNnieYOLOPoseDeinit failed!\n", s32Ret);
    return HI_FAILURE;
}

int YOLOPoseCreate(SAMPLE_SVP_NNIE_CFG_S **model, const char* modelFile)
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

    /*
     * 加载YOLOPose模型
     * Load YOLOPose model
     */
    SAMPLE_SVP_TRACE_INFO("YOLOPose Load model!\n");
    s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel((char*)modelFile, &g_stYOLOPoseModel);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOPose_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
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
    SAMPLE_SVP_TRACE_INFO("YOLOPose parameter initialization!\n");
    g_stYOLOPoseNnieParam.pstModel = &g_stYOLOPoseModel.stModel;
    s32Ret = SvpNnieYOLOPoseParamInit(self, &g_stYOLOPoseNnieParam, &g_stYOLOPoseSoftwareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOPose_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SvpNnieYOLOPoseParamInit failed!\n");

    /*
     * 模型关键数据
     * Model important information
     */
    SAMPLE_PRT("model={ type=%x, frmNum=%u, chnNum=%u, w=%u, h=%u, stride=%u }\n",
        g_stYOLOPoseNnieParam.astSegData[0].astSrc[0].enType,
        g_stYOLOPoseNnieParam.astSegData[0].astSrc[0].u32Num,
        g_stYOLOPoseNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Chn,
        g_stYOLOPoseNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Width,
        g_stYOLOPoseNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Height,
        g_stYOLOPoseNnieParam.astSegData[0].astSrc[0].u32Stride);

    /*
     * 记录TskBuf地址信息
     * Record TskBuf address information
     */
    s32Ret = HI_MPI_SVP_NNIE_AddTskBuf(&(g_stYOLOPoseNnieParam.astForwardCtrl[0].stTskBuf));
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOPose_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,HI_MPI_SVP_NNIE_AddTskBuf failed!\n");
    *model = self;
    return 0;

    YOLOPose_FAIL_0:
        SvpNnieYOLOPoseDeinit(&g_stYOLOPoseNnieParam, &g_stYOLOPoseSoftwareParam, &g_stYOLOPoseModel);
        *model = NULL;
        return -1;
}

void YOLOPoseFetchRes(SVP_BLOB_S *pstDstRoi, SVP_BLOB_S *pstDstScore, SVP_BLOB_S *pstDstKeypoint,
    PoseDetectObjInfo resBuf[], int resSize, int* resLen)
{
    HI_ASSERT(resSize > 0);

    HI_U32 i;
    HI_U32 j;
    HI_FLOAT f32Score;

    HI_S32* ps32Score = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstScore->u64VirAddr);
    HI_S32* ps32Roi = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstRoi->u64VirAddr);
    HI_S32* ps32Keypoint = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstKeypoint->u64VirAddr);
    HI_U32 u32ResNum = g_stYOLOPoseSoftwareParam.u32MaxRoiNum;

    int resId = 0;
    *resLen = 0;
    memset_s(resBuf, resSize * sizeof(resBuf[0]), 0x00, resSize * sizeof(resBuf[0]));
    for (j = 0; j < u32ResNum; j++) {
        f32Score = (HI_FLOAT)ps32Score[j] / SAMPLE_SVP_NNIE_QUANT_BASE;
        if (f32Score < THRESH_MIN) {
            break;
        }
        if (resId >= resSize) {
            SAMPLE_PRT("YOLOv8Pose resBuf full\n");
            break;
        }

        resBuf[resId].score = f32Score;
        for (i = 0; i < 51; i++) {
            resBuf[resId].keypoint[i / 3][i % 3] = ps32Keypoint[51 * j + i];
        }
        RectBox *box = &resBuf[resId].box;
        box->xmin = ps32Roi[j * SAMPLE_SVP_NNIE_COORDI_NUM];
        box->ymin = ps32Roi[j * SAMPLE_SVP_NNIE_COORDI_NUM + 1];
        box->xmax = ps32Roi[j * SAMPLE_SVP_NNIE_COORDI_NUM + 2];
        box->ymax = ps32Roi[j * SAMPLE_SVP_NNIE_COORDI_NUM + 3];
        // SAMPLE_PRT("XYXY? %d  %d  %d  %d\n", box->xmin, box->ymin, box->xmax, box->ymax);
        if (box->xmin >= box->xmax || box->ymin >= box->ymax) {
            SAMPLE_PRT("yolo8_orig: {%d, %d, %d, %d}, %f, discard for coord ERR\n",
                box->xmin, box->ymin, box->xmax, box->ymax, f32Score);
        } else {
            resId++;
        }
    }

    *resLen = resId;
}

/*
* 对一帧图像进行推理
* Calculate a frame of image
*/
int YOLOPoseCalImg(SAMPLE_SVP_NNIE_CFG_S* self, const IVE_IMAGE_S *img, PoseDetectObjInfo resBuf[], int resSize, int* resLen)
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
    s32Ret = FillNnieByImg(self, &g_stYOLOPoseNnieParam, 0, 0, img);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOPose_FAIL_1, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_FillSrcData failed!\n");

    /*
     * NNIE推理(process the 0-th segment)
     * NNIE process(process the 0-th segment)
     */
    stProcSegIdx.u32SegIdx = 0;
    s32Ret = SAMPLE_SVP_NNIE_Forward(&g_stYOLOPoseNnieParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOPose_FAIL_1, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_Forward failed!\n");

    /*
     * CPU处理
     * 如果用户更改了网络结构，请确保SAMPLE_SVP_NNIE_Cnn_GetTopN函数的输入数据是正确的
     *
     * Software process
     * if user has changed net struct, please make sure SAMPLE_SVP_NNIE_Cnn_GetTopN
     * function's input datas are correct
     */
    s32Ret = SVP_NNIE_YOLOv8POSE_GetResult(&g_stYOLOPoseNnieParam, &g_stYOLOPoseSoftwareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOPose_FAIL_1, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SVP_NNIE_YOLOPose_HeadAndPost failed!\n");

    /*
     * 打印结果
     * Print result
     */
    YOLOPoseFetchRes(&g_stYOLOPoseSoftwareParam.stDstRoi, &g_stYOLOPoseSoftwareParam.stDstScore,
        &g_stYOLOPoseSoftwareParam.stDstKeypoint, resBuf, resSize, resLen);
    return 0;
    YOLOPose_FAIL_1:
        return -1;
}

/*
* 销毁CNN模型
* Destroy CNN model
*/
void YOLOPoseDestroy(SAMPLE_SVP_NNIE_CFG_S *self)
{
    HI_S32 s32Ret;

    /*
     * 移除TskBuf地址信息
     * Remove TskBuf address information
     */
    s32Ret = HI_MPI_SVP_NNIE_RemoveTskBuf(&(g_stYOLOPoseNnieParam.astForwardCtrl[0].stTskBuf));
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOPose_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,HI_MPI_SVP_NNIE_RemoveTskBuf failed!\n");

    YOLOPose_FAIL_0:
        SvpNnieYOLOPoseDeinit(&g_stYOLOPoseNnieParam, &g_stYOLOPoseSoftwareParam, &g_stYOLOPoseModel);
    free(self);
}

static HI_S32 SvpNniePose3DSoftwareParaInit(SAMPLE_SVP_NNIE_CFG_S* pstNnieCfg,
    SAMPLE_SVP_NNIE_PARAM_S *pstPose3DPara, SAMPLE_SVP_NNIE_POSE3D_SOFTWARE_PARAM_S* pstPose3DSoftWarePara)
{
    HI_U32 u32TotalSize = 0;
    HI_U32 u32KeypointNum;
    HI_U32 u32TmpBufTotalSize;
    HI_U32 u32DstKeypointSize;

    HI_U64 u64PhyAddr = 0;
    HI_U8* pu8VirAddr = NULL;
    HI_S32 s32Ret;

    pstPose3DSoftWarePara->u32KeypointNum = 17 * 3;

    /* Malloc assist buffer memory */
    u32KeypointNum = pstPose3DSoftWarePara->u32KeypointNum;
    u32TmpBufTotalSize = SVP_NNIE_POSE3D_GetResultTmpBuf(pstPose3DPara, pstPose3DSoftWarePara);
    u32DstKeypointSize = SAMPLE_SVP_NNIE_ALIGN16(3 * u32KeypointNum * sizeof(HI_U32)); // TODO: 确定后处理需要的内存
    u32TotalSize = u32TotalSize + u32DstKeypointSize + u32TmpBufTotalSize;
    s32Ret = SAMPLE_COMM_SVP_MallocCached("SAMPLE_POSE3D_INIT", NULL, (HI_U64*)&u64PhyAddr,
        (void**)&pu8VirAddr, u32TotalSize);
    SAMPLE_SVP_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,Malloc memory failed!\n");
    memset_s(pu8VirAddr, u32TotalSize, 0, u32TotalSize);
    SAMPLE_COMM_SVP_FlushCache(u64PhyAddr, (void*)pu8VirAddr, u32TotalSize);

    /* set each tmp buffer addr */
    pstPose3DSoftWarePara->stGetResultTmpBuf.u64PhyAddr = u64PhyAddr;
    pstPose3DSoftWarePara->stGetResultTmpBuf.u64VirAddr = (HI_U64)((HI_UL)pu8VirAddr);

    /*
     * 设置结果blob
     * Set result blob
     */
    pstPose3DSoftWarePara->stDstKeypoint.enType = SVP_BLOB_TYPE_S32;
    pstPose3DSoftWarePara->stDstKeypoint.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize;
    pstPose3DSoftWarePara->stDstKeypoint.u64VirAddr = (HI_U64)((HI_UL)pu8VirAddr + u32TmpBufTotalSize);
    pstPose3DSoftWarePara->stDstKeypoint.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(3 * u32KeypointNum * sizeof(HI_U32));
    pstPose3DSoftWarePara->stDstKeypoint.u32Num = 1;
    pstPose3DSoftWarePara->stDstKeypoint.unShape.stWhc.u32Chn = 1;
    pstPose3DSoftWarePara->stDstKeypoint.unShape.stWhc.u32Height = 1;
    pstPose3DSoftWarePara->stDstKeypoint.unShape.stWhc.u32Width = 3 * u32KeypointNum;

    return s32Ret;
}

static HI_S32 SvpNniePose3DSoftwareDeinit(SAMPLE_SVP_NNIE_POSE3D_SOFTWARE_PARAM_S* pstSoftWareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    SAMPLE_SVP_CHECK_EXPR_RET(pstSoftWareParam == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstSoftWareParam can't be NULL!\n");
    if (pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr != 0 && pstSoftWareParam->stGetResultTmpBuf.u64VirAddr != 0) {
        SAMPLE_SVP_MMZ_FREE(pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr,
        pstSoftWareParam->stGetResultTmpBuf.u64VirAddr);
        pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr = 0;
        pstSoftWareParam->stGetResultTmpBuf.u64VirAddr = 0;
        pstSoftWareParam->stDstKeypoint.u64PhyAddr = 0;
        pstSoftWareParam->stDstKeypoint.u64VirAddr = 0;
    }
    return s32Ret;
}

static HI_S32 SvpNniePose3DDeinit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_POSE3D_SOFTWARE_PARAM_S* pstSoftWareParam, SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel)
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
        s32Ret = SvpNniePose3DSoftwareDeinit(pstSoftWareParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SvpNniePose3DSoftwareDeinit failed!\n");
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

static HI_S32 SvpNniePose3DParamInit(SAMPLE_SVP_NNIE_CFG_S* pstNnieCfg,
    SAMPLE_SVP_NNIE_PARAM_S *pstPose3DPara, SAMPLE_SVP_NNIE_POSE3D_SOFTWARE_PARAM_S* pstPose3DSoftWarePara)
{
    HI_S32 s32Ret;
    /*
     * 初始化hardware参数
     * Init hardware param
     */
    s32Ret = SAMPLE_COMM_SVP_NNIE_ParamInit(pstNnieCfg, pstPose3DPara);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SVP_NNIE_ParamInit failed!\n", s32Ret);

    /*
     * 初始化software参数
     * Init software param
     */
    if (pstPose3DSoftWarePara != NULL) {
        s32Ret = SvpNniePose3DSoftwareParaInit(pstNnieCfg, pstPose3DPara, pstPose3DSoftWarePara);
        SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error(%#x),SvpNniePose3DSoftwareParaInit failed!\n", s32Ret);
    }

    return s32Ret;
    INIT_FAIL_0:
        s32Ret = SvpNniePose3DDeinit(pstPose3DPara, pstPose3DSoftWarePara, NULL);
    SAMPLE_SVP_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SvpNniePose3DDeinit failed!\n", s32Ret);
    return HI_FAILURE;
}

int Pose3DCreate(SAMPLE_SVP_NNIE_CFG_S **model, const char* modelFile)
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

    /*
     * 加载YOLOPose模型
     * Load YOLOPose model
     */
    SAMPLE_SVP_TRACE_INFO("Pose3D Load model!\n");
    s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel((char*)modelFile, &g_stPose3DModel);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Pose3D_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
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
    SAMPLE_SVP_TRACE_INFO("Pose3D parameter initialization!\n");
    g_stPose3DNnieParam.pstModel = &g_stPose3DModel.stModel;
    s32Ret = SvpNniePose3DParamInit(self, &g_stPose3DNnieParam, &g_stPose3DSoftwareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Pose3D_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SvpNniePose3DParamInit failed!\n");

    // 分配对齐内存 (NNIE通常需要16字节对齐)
    HI_U32 bufferSize = SAMPLE_SVP_NNIE_ALIGN16(POSE_AVERAGE_NUM * 17 * 2 * sizeof(HI_S32));
    s32Ret = SAMPLE_COMM_SVP_MallocCached("KEYPOINTS_BLOB_INIT", NULL, (HI_U64*)&KeyPoints_u64PhyAddr,
    (void**)&KeyPoints_pu8VirAddr, bufferSize);
    SAMPLE_SVP_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,Malloc memory failed! (KeyPoints)\n");
    memset_s(KeyPoints_pu8VirAddr, bufferSize, 0, bufferSize);
    SAMPLE_COMM_SVP_FlushCache(KeyPoints_u64PhyAddr, (void*)KeyPoints_pu8VirAddr, bufferSize);

    /*
     * 模型关键数据
     * Model important information
     */
    SAMPLE_PRT("model={ type=%x, frmNum=%u, chnNum=%u, w=%u, h=%u, stride=%u }\n",
        g_stPose3DNnieParam.astSegData[0].astSrc[0].enType,
        g_stPose3DNnieParam.astSegData[0].astSrc[0].u32Num,
        g_stPose3DNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Chn,
        g_stPose3DNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Width,
        g_stPose3DNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Height,
        g_stPose3DNnieParam.astSegData[0].astSrc[0].u32Stride);

    /*
     * 记录TskBuf地址信息
     * Record TskBuf address information
     */
    s32Ret = HI_MPI_SVP_NNIE_AddTskBuf(&(g_stPose3DNnieParam.astForwardCtrl[0].stTskBuf));
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Pose3D_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,HI_MPI_SVP_NNIE_AddTskBuf failed!\n");
    *model = self;
    return 0;

    Pose3D_FAIL_0:
        SvpNniePose3DDeinit(&g_stPose3DNnieParam, &g_stPose3DSoftwareParam, &g_stPose3DModel);
        *model = NULL;
        return -1;
}

// 创建并初始化IVE_IMAGE_S结构
IVE_IMAGE_S2* CreateInputImage(const int inputArray[][17][3], int front)
{
    int i, j, k;
    HI_S32 s32Ret;
    HI_U64 u64TempAddr = 0;
    HI_S32 *pf32Permute;

    // FP32类型 - 直接复制 (转换顺序)
    u64TempAddr = (HI_U64)((HI_UL)KeyPoints_pu8VirAddr);
    pf32Permute = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, u64TempAddr);
    for (i = 0; i < POSE_AVERAGE_NUM; i++) {
        k = (front + i) % POSE_AVERAGE_NUM;
        pf32Permute[0*POSE_AVERAGE_NUM + i] = (inputArray[k][11][0] + inputArray[k][12][0]) / 2 * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[1*POSE_AVERAGE_NUM + i] = (inputArray[k][11][1] + inputArray[k][12][1]) / 2 * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[16*POSE_AVERAGE_NUM + i] = (inputArray[k][5][0] + inputArray[k][6][0]) / 2 * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[17*POSE_AVERAGE_NUM + i] = (inputArray[k][5][1] + inputArray[k][6][1]) / 2 * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[14*POSE_AVERAGE_NUM + i] = (pf32Permute[0*POSE_AVERAGE_NUM + i] + pf32Permute[16*POSE_AVERAGE_NUM + i]) / 2;
        pf32Permute[15*POSE_AVERAGE_NUM + i] = (pf32Permute[1*POSE_AVERAGE_NUM + i] + pf32Permute[17*POSE_AVERAGE_NUM + i]) / 2;
        pf32Permute[20*POSE_AVERAGE_NUM + i] = (inputArray[k][1][0] + inputArray[k][2][0]) / 2 * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[21*POSE_AVERAGE_NUM + i] = (inputArray[k][1][1] + inputArray[k][2][1]) / 2 * SAMPLE_SVP_NNIE_QUANT_BASE;

        pf32Permute[2*POSE_AVERAGE_NUM + i] = inputArray[k][12][0] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[3*POSE_AVERAGE_NUM + i] = inputArray[k][12][1] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[4*POSE_AVERAGE_NUM + i] = inputArray[k][14][0] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[5*POSE_AVERAGE_NUM + i] = inputArray[k][14][1] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[6*POSE_AVERAGE_NUM + i] = inputArray[k][16][0] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[7*POSE_AVERAGE_NUM + i] = inputArray[k][16][1] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[8*POSE_AVERAGE_NUM + i] = inputArray[k][11][0] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[9*POSE_AVERAGE_NUM + i] = inputArray[k][11][1] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[10*POSE_AVERAGE_NUM + i] = inputArray[k][13][0] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[11*POSE_AVERAGE_NUM + i] = inputArray[k][13][1] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[12*POSE_AVERAGE_NUM + i] = inputArray[k][15][0] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[13*POSE_AVERAGE_NUM + i] = inputArray[k][15][1] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[18*POSE_AVERAGE_NUM + i] = inputArray[k][0][0] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[19*POSE_AVERAGE_NUM + i] = inputArray[k][0][1] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[22*POSE_AVERAGE_NUM + i] = inputArray[k][5][0] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[23*POSE_AVERAGE_NUM + i] = inputArray[k][5][1] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[24*POSE_AVERAGE_NUM + i] = inputArray[k][7][0] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[25*POSE_AVERAGE_NUM + i] = inputArray[k][7][1] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[26*POSE_AVERAGE_NUM + i] = inputArray[k][9][0] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[27*POSE_AVERAGE_NUM + i] = inputArray[k][9][1] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[28*POSE_AVERAGE_NUM + i] = inputArray[k][6][0] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[29*POSE_AVERAGE_NUM + i] = inputArray[k][6][1] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[30*POSE_AVERAGE_NUM + i] = inputArray[k][8][0] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[31*POSE_AVERAGE_NUM + i] = inputArray[k][8][1] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[32*POSE_AVERAGE_NUM + i] = inputArray[k][10][0] * SAMPLE_SVP_NNIE_QUANT_BASE;
        pf32Permute[33*POSE_AVERAGE_NUM + i] = inputArray[k][10][1] * SAMPLE_SVP_NNIE_QUANT_BASE;
    }

    SAMPLE_COMM_SVP_FlushCache(KeyPoints_u64PhyAddr, (void*)KeyPoints_pu8VirAddr, POSE_AVERAGE_NUM*2*17*sizeof(HI_S32));
    // SAMPLE_PRT("Processed head data: %d %d\n", pf32Permute[20] / 4096, pf32Permute[21] / 4096);

    // 创建并填充IVE_IMAGE_S结构
    IVE_IMAGE_S2* img = (IVE_IMAGE_S2*)malloc(sizeof(IVE_IMAGE_S2));
    if (!img) {
        SAMPLE_PRT("Memory allocation failed!\n");
        return NULL;
    }
    memset(img, 0, sizeof(IVE_IMAGE_S));

    // 设置图像参数 (1x1图像，34个"通道")
    for (i = 0; i < 34; i++) {
        img->au64PhyAddr[i] = KeyPoints_u64PhyAddr + i * sizeof(HI_S32) * POSE_AVERAGE_NUM;
        img->au64VirAddr[i] = (HI_U64)((HI_UL)KeyPoints_pu8VirAddr + i * sizeof(HI_S32) * POSE_AVERAGE_NUM);
        img->au32Stride[i] = 1;  // 行跨度 = 宽度(1) * 元素大小
    }
    img->u32Width = 1;                     // 宽度
    img->u32Height = POSE_AVERAGE_NUM;                    // 高度
    img->enType = SVP_BLOB_TYPE_S32;

    return img;
}

void Pose3DFetchRes(SVP_BLOB_S *pstDstKeypoint, Pose3DInfo resBuf[])
{
    HI_U32 i;
    HI_U32 j;

    HI_S32* ps32Keypoint = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstKeypoint->u64VirAddr);

    HI_U32 resSize = 1;
    memset_s(resBuf, resSize * sizeof(resBuf[0]), 0x00, resSize * sizeof(resBuf[0]));
    for (i = 0; i < 17; i++) {
        for (j = 0; j < 3; j++) {
            resBuf[0].keypoint[i][j] = ps32Keypoint[i*3+j];
        }
    }
//     SAMPLE_PRT("Head data: %d %d %d\n", ps32Keypoint[30],ps32Keypoint[31],ps32Keypoint[32]);
//     SAMPLE_PRT("Left shoulder data: %d %d %d\n", ps32Keypoint[33],ps32Keypoint[34],ps32Keypoint[35]);
//     SAMPLE_PRT("Right shoulder data: %d %d %d\n", ps32Keypoint[42],ps32Keypoint[43],ps32Keypoint[44]);
//     SAMPLE_PRT("Left knee data: %d %d %d\n", ps32Keypoint[12],ps32Keypoint[13],ps32Keypoint[14]);
//     SAMPLE_PRT("Right knee data: %d %d %d\n", ps32Keypoint[6],ps32Keypoint[7],ps32Keypoint[8]);
 }

int Pose3DCalPoints(SAMPLE_SVP_NNIE_CFG_S* self, const int Keypoints[][17][3], Pose3DInfo resBuf[], int front)
{
    HI_S32 s32Ret;
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = {0};
    SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S stProcSegIdx = {0};

    // SAMPLE_PRT("Original nose data: %d %d\n", Keypoints[0][0],Keypoints[0][1]);
    IVE_IMAGE_S2 *img = CreateInputImage(Keypoints, front);

    /*
     * 填充源数据
     * Fill src data
     */
    self->pszPic = NULL;
    stInputDataIdx.u32SegIdx = 0;
    stInputDataIdx.u32NodeIdx = 0;
    s32Ret = FillNnieByImg2(self, &g_stPose3DNnieParam, 0, 0, img);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Pose3D_FAIL_1, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_FillSrcData failed!\n");

    /*
     * NNIE推理(process the 0-th segment)
     * NNIE process(process the 0-th segment)
     */
    stProcSegIdx.u32SegIdx = 0;
    s32Ret = SAMPLE_SVP_NNIE_Forward(&g_stPose3DNnieParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Pose3D_FAIL_1, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_Forward failed!\n");

    /*
     * CPU处理
     * 如果用户更改了网络结构，请确保SAMPLE_SVP_NNIE_Cnn_GetTopN函数的输入数据是正确的
     *
     * Software process
     * if user has changed net struct, please make sure SAMPLE_SVP_NNIE_Cnn_GetTopN
     * function's input datas are correct
     */
    s32Ret = SVP_NNIE_POSE3D_GetResult(&g_stPose3DNnieParam, &g_stPose3DSoftwareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Pose3D_FAIL_1, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SVP_NNIE_Pose3D_HeadAndPost failed!\n");

    free(img);

    /*
     * 打印结果
     * Print result
     */
    Pose3DFetchRes(&g_stPose3DSoftwareParam.stDstKeypoint, resBuf);
    return 0;
    Pose3D_FAIL_1:
        return -1;
}

void Pose3DDestroy(SAMPLE_SVP_NNIE_CFG_S *self)
{
    HI_S32 s32Ret;

    /*
     * 移除TskBuf地址信息
     * Remove TskBuf address information
     */
    s32Ret = HI_MPI_SVP_NNIE_RemoveTskBuf(&(g_stPose3DNnieParam.astForwardCtrl[0].stTskBuf));
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Pose3D_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,HI_MPI_SVP_NNIE_RemoveTskBuf failed!\n");

    Pose3D_FAIL_0:
        SvpNniePose3DDeinit(&g_stPose3DNnieParam, &g_stPose3DSoftwareParam, &g_stPose3DModel);
    free(self);
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
