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
extern "C"
{
#endif
#endif /* End of #ifdef __cplusplus */

#define USLEEP_TIME 100 // 100: usleep time, in microseconds

#define ARRAY_SUBSCRIPT_0 0
#define ARRAY_SUBSCRIPT_1 1
#define ARRAY_SUBSCRIPT_2 2
#define ARRAY_SUBSCRIPT_3 3
#define ARRAY_SUBSCRIPT_4 4
#define ARRAY_SUBSCRIPT_5 5
#define ARRAY_SUBSCRIPT_6 6
#define ARRAY_SUBSCRIPT_7 7
#define ARRAY_SUBSCRIPT_8 8
#define ARRAY_SUBSCRIPT_9 9

#define ARRAY_SUBSCRIPT_OFFSET_1 1
#define ARRAY_SUBSCRIPT_OFFSET_2 2
#define ARRAY_SUBSCRIPT_OFFSET_3 3

#define THRESH_MIN 0.25

    /* cnn parameter */
    static SAMPLE_SVP_NNIE_MODEL_S g_stResnetModel = {0};
    static SAMPLE_SVP_NNIE_PARAM_S g_stResnetNnieParam = {0};
    static SAMPLE_SVP_NNIE_Resnet_SOFTWARE_PARAM_S g_stResnetSoftwareParam = {0};
    static HI_FLOAT *yaw_pitch_ptr = NULL;
    /* function : Resnet software para init */
    static HI_S32 SAMPLE_SVP_NNIE_Resnet_SoftwareInit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
                                                   SAMPLE_SVP_NNIE_Resnet_SOFTWARE_PARAM_S *pstSoftWareParam)
    {
        HI_U32 i = 0;
        HI_S32 s32Ret = HI_SUCCESS;
        HI_U32 u32ClassNum = 0;
        HI_U32 u32TotalSize = 0;
        HI_U32 u32DstRoiSize = 0;
        HI_U32 u32DstScoreSize = 0;
        HI_U32 u32ClassRoiNumSize = 0;
        HI_U32 u32TmpBufTotalSize = 0;
        HI_U64 u64PhyAddr = 0;
        HI_U8 *pu8VirAddr = NULL;

        /* Set Conv Parameters */
        /* the Resnet sample report resule is after permute operation,
         conv result is (C, H, W), after permute, the report node's
         (C1, H1, W1) is (H, W, C), the stride of report result is aligned according to C dim */
        for (i = 0; i < SAMPLE_SVP_NNIE_Resnet_REPORT_NODE_NUM; i++)
        {
            pstSoftWareParam->au32ConvHeight[i] = pstNnieParam->pstModel->astSeg[0].astDstNode[i].unShape.stWhc.u32Chn;
            pstSoftWareParam->au32ConvWidth[i] = pstNnieParam->pstModel->astSeg[0].astDstNode[i].unShape.stWhc.u32Height;
            pstSoftWareParam->au32ConvChannel[i] = pstNnieParam->pstModel->astSeg[0].astDstNode[i].unShape.stWhc.u32Width;
            if (i % 2 == 1)
            { // only need to set the odd index parameter
                pstSoftWareParam->au32ConvStride[i / 2] =
                    SAMPLE_SVP_NNIE_ALIGN16(pstSoftWareParam->au32ConvChannel[i] * sizeof(HI_U32)) / sizeof(HI_U32);
            }
        }

        /* Set PriorBox Parameters */
        /* The values of the following parameters are related to algorithm principles.
            For details, see related algorithms. */
        pstSoftWareParam->au32PriorBoxWidth[0] = 38;
        pstSoftWareParam->au32PriorBoxWidth[1] = 19;
        pstSoftWareParam->au32PriorBoxWidth[2] = 10;
        pstSoftWareParam->au32PriorBoxWidth[3] = 5;
        pstSoftWareParam->au32PriorBoxWidth[4] = 3;
        pstSoftWareParam->au32PriorBoxWidth[5] = 1;

        pstSoftWareParam->au32PriorBoxHeight[0] = 38;
        pstSoftWareParam->au32PriorBoxHeight[1] = 19;
        pstSoftWareParam->au32PriorBoxHeight[2] = 10;
        pstSoftWareParam->au32PriorBoxHeight[3] = 5;
        pstSoftWareParam->au32PriorBoxHeight[4] = 3;
        pstSoftWareParam->au32PriorBoxHeight[5] = 1;

        pstSoftWareParam->u32OriImHeight = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Height;
        pstSoftWareParam->u32OriImWidth = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Width;

        pstSoftWareParam->af32PriorBoxMinSize[0][0] = 30.0f;
        pstSoftWareParam->af32PriorBoxMinSize[1][0] = 60.0f;
        pstSoftWareParam->af32PriorBoxMinSize[2][0] = 111.0f;
        pstSoftWareParam->af32PriorBoxMinSize[3][0] = 162.0f;
        pstSoftWareParam->af32PriorBoxMinSize[4][0] = 213.0f;
        pstSoftWareParam->af32PriorBoxMinSize[5][0] = 264.0f;

        pstSoftWareParam->af32PriorBoxMaxSize[0][0] = 60.0f;
        pstSoftWareParam->af32PriorBoxMaxSize[1][0] = 111.0f;
        pstSoftWareParam->af32PriorBoxMaxSize[2][0] = 162.0f;
        pstSoftWareParam->af32PriorBoxMaxSize[3][0] = 213.0f;
        pstSoftWareParam->af32PriorBoxMaxSize[4][0] = 264.0f;
        pstSoftWareParam->af32PriorBoxMaxSize[5][0] = 315.0f;

        pstSoftWareParam->u32MinSizeNum = 1;
        pstSoftWareParam->u32MaxSizeNum = 1;
        pstSoftWareParam->bFlip = HI_TRUE;
        pstSoftWareParam->bClip = HI_FALSE;

        pstSoftWareParam->au32InputAspectRatioNum[0] = 1;
        pstSoftWareParam->au32InputAspectRatioNum[1] = 2;
        pstSoftWareParam->au32InputAspectRatioNum[2] = 2;
        pstSoftWareParam->au32InputAspectRatioNum[3] = 2;
        pstSoftWareParam->au32InputAspectRatioNum[4] = 1;
        pstSoftWareParam->au32InputAspectRatioNum[5] = 1;

        pstSoftWareParam->af32PriorBoxAspectRatio[0][0] = 2;
        pstSoftWareParam->af32PriorBoxAspectRatio[0][1] = 0;
        pstSoftWareParam->af32PriorBoxAspectRatio[1][0] = 2;
        pstSoftWareParam->af32PriorBoxAspectRatio[1][1] = 3;
        pstSoftWareParam->af32PriorBoxAspectRatio[2][0] = 2;
        pstSoftWareParam->af32PriorBoxAspectRatio[2][1] = 3;
        pstSoftWareParam->af32PriorBoxAspectRatio[3][0] = 2;
        pstSoftWareParam->af32PriorBoxAspectRatio[3][1] = 3;
        pstSoftWareParam->af32PriorBoxAspectRatio[4][0] = 2;
        pstSoftWareParam->af32PriorBoxAspectRatio[4][1] = 0;
        pstSoftWareParam->af32PriorBoxAspectRatio[5][0] = 2;
        pstSoftWareParam->af32PriorBoxAspectRatio[5][1] = 0;

        pstSoftWareParam->af32PriorBoxStepWidth[0] = 8;
        pstSoftWareParam->af32PriorBoxStepWidth[1] = 16;
        pstSoftWareParam->af32PriorBoxStepWidth[2] = 32;
        pstSoftWareParam->af32PriorBoxStepWidth[3] = 64;
        pstSoftWareParam->af32PriorBoxStepWidth[4] = 100;
        pstSoftWareParam->af32PriorBoxStepWidth[5] = 300;

        pstSoftWareParam->af32PriorBoxStepHeight[0] = 8;
        pstSoftWareParam->af32PriorBoxStepHeight[1] = 16;
        pstSoftWareParam->af32PriorBoxStepHeight[2] = 32;
        pstSoftWareParam->af32PriorBoxStepHeight[3] = 64;
        pstSoftWareParam->af32PriorBoxStepHeight[4] = 100;
        pstSoftWareParam->af32PriorBoxStepHeight[5] = 300;

        pstSoftWareParam->f32Offset = 0.5f;

        pstSoftWareParam->as32PriorBoxVar[0] = (HI_S32)(0.1f * SAMPLE_SVP_NNIE_QUANT_BASE);
        pstSoftWareParam->as32PriorBoxVar[1] = (HI_S32)(0.1f * SAMPLE_SVP_NNIE_QUANT_BASE);
        pstSoftWareParam->as32PriorBoxVar[2] = (HI_S32)(0.2f * SAMPLE_SVP_NNIE_QUANT_BASE);
        pstSoftWareParam->as32PriorBoxVar[3] = (HI_S32)(0.2f * SAMPLE_SVP_NNIE_QUANT_BASE);

        /* Set Softmax Parameters */
        pstSoftWareParam->u32SoftMaxInHeight = 21;
        pstSoftWareParam->au32SoftMaxInChn[0] = 121296;
        pstSoftWareParam->au32SoftMaxInChn[1] = 45486;
        pstSoftWareParam->au32SoftMaxInChn[2] = 12600;
        pstSoftWareParam->au32SoftMaxInChn[3] = 3150;
        pstSoftWareParam->au32SoftMaxInChn[4] = 756;
        pstSoftWareParam->au32SoftMaxInChn[5] = 84;

        pstSoftWareParam->u32ConcatNum = 6;
        pstSoftWareParam->u32SoftMaxOutWidth = 1;
        pstSoftWareParam->u32SoftMaxOutHeight = 21;
        pstSoftWareParam->u32SoftMaxOutChn = 8732;

        /* Set DetectionOut Parameters */
        pstSoftWareParam->u32ClassNum = 21;
        pstSoftWareParam->u32TopK = 400;
        pstSoftWareParam->u32KeepTopK = 200;
        pstSoftWareParam->u32NmsThresh = (HI_U32)(0.3f * SAMPLE_SVP_NNIE_QUANT_BASE);
        pstSoftWareParam->u32ConfThresh = (HI_U32)(0.000245f * SAMPLE_SVP_NNIE_QUANT_BASE);
        pstSoftWareParam->au32DetectInputChn[0] = 23104;
        pstSoftWareParam->au32DetectInputChn[1] = 8664;
        pstSoftWareParam->au32DetectInputChn[2] = 2400;
        pstSoftWareParam->au32DetectInputChn[3] = 600;
        pstSoftWareParam->au32DetectInputChn[4] = 144;
        pstSoftWareParam->au32DetectInputChn[5] = 16;

        /* Malloc assist buffer memory */
        u32ClassNum = pstSoftWareParam->u32ClassNum;
        u32TotalSize = SAMPLE_SVP_NNIE_Resnet_GetResultTmpBuf(pstNnieParam, pstSoftWareParam);
        SAMPLE_SVP_CHECK_EXPR_RET(u32TotalSize == 0, HI_ERR_SVP_NNIE_ILLEGAL_PARAM, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                  "Error, SAMPLE_SVP_NNIE_Resnet_GetResultTmpBuf failed!\n");
        u32DstRoiSize =
            SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32TopK * sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
        u32DstScoreSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32TopK * sizeof(HI_U32));
        u32ClassRoiNumSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
        u32TotalSize = u32TotalSize + u32DstRoiSize + u32DstScoreSize + u32ClassRoiNumSize;
        s32Ret = SAMPLE_COMM_SVP_MallocCached("SAMPLE_Resnet_INIT", NULL, (HI_U64 *)&u64PhyAddr, (void **)&pu8VirAddr,
                                              u32TotalSize);
        SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                  "Error,Malloc memory failed!\n");
        (HI_VOID) memset_s(pu8VirAddr, u32TotalSize, 0, u32TotalSize);
        SAMPLE_COMM_SVP_FlushCache(u64PhyAddr, (void *)pu8VirAddr, u32TotalSize);

        /* set each tmp buffer addr */
        pstSoftWareParam->stPriorBoxTmpBuf.u64PhyAddr = u64PhyAddr;
        pstSoftWareParam->stPriorBoxTmpBuf.u64VirAddr = (HI_U64)((HI_UINTPTR_T)pu8VirAddr);

        pstSoftWareParam->stSoftMaxTmpBuf.u64PhyAddr = u64PhyAddr + pstSoftWareParam->stPriorBoxTmpBuf.u32Size;
        pstSoftWareParam->stSoftMaxTmpBuf.u64VirAddr =
            (HI_U64)((HI_UINTPTR_T)pu8VirAddr + pstSoftWareParam->stPriorBoxTmpBuf.u32Size);

        pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr =
            u64PhyAddr + pstSoftWareParam->stPriorBoxTmpBuf.u32Size + pstSoftWareParam->stSoftMaxTmpBuf.u32Size;
        pstSoftWareParam->stGetResultTmpBuf.u64VirAddr = (HI_U64)((HI_UINTPTR_T)pu8VirAddr +
                                                                  pstSoftWareParam->stPriorBoxTmpBuf.u32Size + pstSoftWareParam->stSoftMaxTmpBuf.u32Size);

        u32TmpBufTotalSize = pstSoftWareParam->stPriorBoxTmpBuf.u32Size + pstSoftWareParam->stSoftMaxTmpBuf.u32Size +
                             pstSoftWareParam->stGetResultTmpBuf.u32Size;

        /* set result blob */
        pstSoftWareParam->stDstRoi.enType = SVP_BLOB_TYPE_S32;
        pstSoftWareParam->stDstRoi.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize;
        pstSoftWareParam->stDstRoi.u64VirAddr = (HI_U64)((HI_UINTPTR_T)pu8VirAddr + u32TmpBufTotalSize);
        pstSoftWareParam->stDstRoi.u32Stride =
            SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32TopK * sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
        pstSoftWareParam->stDstRoi.u32Num = 1;
        pstSoftWareParam->stDstRoi.unShape.stWhc.u32Chn = 1;
        pstSoftWareParam->stDstRoi.unShape.stWhc.u32Height = 1;
        pstSoftWareParam->stDstRoi.unShape.stWhc.u32Width =
            u32ClassNum * pstSoftWareParam->u32TopK * SAMPLE_SVP_NNIE_COORDI_NUM;

        pstSoftWareParam->stDstScore.enType = SVP_BLOB_TYPE_S32;
        pstSoftWareParam->stDstScore.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize;
        pstSoftWareParam->stDstScore.u64VirAddr =
            SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr) + u32TmpBufTotalSize + u32DstRoiSize;
        pstSoftWareParam->stDstScore.u32Stride =
            SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32TopK * sizeof(HI_U32));
        pstSoftWareParam->stDstScore.u32Num = 1;
        pstSoftWareParam->stDstScore.unShape.stWhc.u32Chn = 1;
        pstSoftWareParam->stDstScore.unShape.stWhc.u32Height = 1;
        pstSoftWareParam->stDstScore.unShape.stWhc.u32Width = u32ClassNum * pstSoftWareParam->u32TopK;

        pstSoftWareParam->stClassRoiNum.enType = SVP_BLOB_TYPE_S32;
        pstSoftWareParam->stClassRoiNum.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize;
        pstSoftWareParam->stClassRoiNum.u64VirAddr =
            SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr) + u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize;
        pstSoftWareParam->stClassRoiNum.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
        pstSoftWareParam->stClassRoiNum.u32Num = 1;
        pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Chn = 1;
        pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Height = 1;
        pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Width = u32ClassNum;

        return s32Ret;
    }

    /* function : Resnet init */
    static HI_S32 SAMPLE_SVP_NNIE_Resnet_ParamInit(SAMPLE_SVP_NNIE_CFG_S *pstCfg, SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
                                                SAMPLE_SVP_NNIE_Resnet_SOFTWARE_PARAM_S *pstSoftWareParam)
    {
        HI_S32 s32Ret = HI_SUCCESS;
        /* init hardware para */
        s32Ret = SAMPLE_COMM_SVP_NNIE_ParamInit(pstCfg, pstNnieParam);
        SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                   "Error(%#x),SAMPLE_COMM_SVP_NNIE_ParamInit failed!\n", s32Ret);

        /* init software para */
        // s32Ret = SAMPLE_SVP_NNIE_Resnet_SoftwareInit(pstNnieParam, pstSoftWareParam);
        // SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        //                            "Error(%#x),SAMPLE_SVP_NNIE_Resnet_SoftwareInit failed!\n", s32Ret);

        return s32Ret;
    INIT_FAIL_0:
        s32Ret = SAMPLE_SVP_NNIE_Resnet_Deinit(pstNnieParam, pstSoftWareParam, NULL);
        SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                  "Error(%#x),SAMPLE_SVP_NNIE_Resnet_Deinit failed!\n", s32Ret);
        return HI_FAILURE;
    }

    /* create Resnet model based mode file */
    int ResnetCreate(SAMPLE_SVP_NNIE_CFG_S **model, const char *modelFile)
    {

        SAMPLE_SVP_NNIE_CFG_S *self;
        HI_U32 u32PicNum = 1;
        HI_S32 s32Ret;

        self = (SAMPLE_SVP_NNIE_CFG_S *)malloc(sizeof(*self));
        HI_ASSERT(self);
        if (memset_s(self, sizeof(*self), 0x00, sizeof(*self)) != EOK)
        {
            HI_ASSERT(0);
        }

        // // Set configuration parameter
        self->pszPic = NULL;
        self->u32MaxInputNum = u32PicNum; // max input image num in each batch
        self->u32MaxRoiNum = 0;
        self->aenNnieCoreId[0] = SVP_NNIE_ID_0; // set NNIE core
        // g_stResnetSoftwareParam.u32TopN = 5;       // 5: value of the u32TopN

        // // Sys init
        // // Resnet Load model
        SAMPLE_SVP_TRACE_INFO("resnet Load model!\n");
        s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel((char *)modelFile, &g_stResnetModel);
        SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Resnet_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                   "Error,SAMPLE_COMM_SVP_NNIE_LoadModel failed!\n");

        // /* Resnet parameter initialization */
        // /* Resnet parameters are set in SAMPLE_SVP_NNIE_Resnet_SoftwareInit,
        //   if user has changed net struct, please make sure the parameter settings in
        //   SAMPLE_SVP_NNIE_Resnet_SoftwareInit function are correct */
        SAMPLE_SVP_TRACE_INFO("Resnet parameter initialization!\n");
        g_stResnetNnieParam.pstModel = &g_stResnetModel.stModel;
        s32Ret = SAMPLE_SVP_NNIE_Resnet_ParamInit(self, &g_stResnetNnieParam, &g_stResnetSoftwareParam);
        SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, Resnet_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                   "Error,SAMPLE_SVP_NNIE_Resnet_ParamInit failed!\n");

        // // Model key information
        SAMPLE_PRT("model={ type=%x, frmNum=%u, chnNum=%u, w=%u, h=%u, stride=%u }\n",
                   g_stResnetNnieParam.astSegData[0].astSrc[0].enType,
                   g_stResnetNnieParam.astSegData[0].astSrc[0].u32Num,
                   g_stResnetNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Chn,
                   g_stResnetNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Width,
                   g_stResnetNnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Height,
                   g_stResnetNnieParam.astSegData[0].astSrc[0].u32Stride);

        // // record tskBuf
        // s32Ret = HI_MPI_SVP_NNIE_AddTskBuf(&(g_stResnetNnieParam.astForwardCtrl[0].stTskBuf));
        // SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Resnet_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        //                            "Error,HI_MPI_SVP_NNIE_AddTskBuf failed!\n");
        *model = self;
        return 0;

    Resnet_FAIL_0:
        SAMPLE_SVP_NNIE_Resnet_Deinit(&g_stResnetNnieParam, &g_stResnetSoftwareParam, &g_stResnetModel);
        *model = NULL;
        return -1;
    }

    static HI_S32 FillNnieByImg(SAMPLE_SVP_NNIE_CFG_S *pstNnieCfg,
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

        /* get data size */
        if (SVP_BLOB_TYPE_U8 <= pstNnieParam->astSegData[segId].astSrc[nodeId].enType &&
            SVP_BLOB_TYPE_YVU422SP >= pstNnieParam->astSegData[segId].astSrc[nodeId].enType)
        {
            u32VarSize = sizeof(HI_U8);
        }
        else
        {
            u32VarSize = sizeof(HI_U32);
        }

        /* fill src data */
        if (SVP_BLOB_TYPE_SEQ_S32 == pstNnieParam->astSegData[segId].astSrc[nodeId].enType)
        {
            HI_ASSERT(0);
        }
        else
        {
            u32Height = pstNnieParam->astSegData[segId].astSrc[nodeId].unShape.stWhc.u32Height;
            u32Width = pstNnieParam->astSegData[segId].astSrc[nodeId].unShape.stWhc.u32Width;
            u32Chn = pstNnieParam->astSegData[segId].astSrc[nodeId].unShape.stWhc.u32Chn;
            u32Stride = pstNnieParam->astSegData[segId].astSrc[nodeId].u32Stride;
            pu8PicAddr = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U8,
                                                            pstNnieParam->astSegData[segId].astSrc[nodeId].u64VirAddr);

            if (SVP_BLOB_TYPE_YVU420SP == pstNnieParam->astSegData[segId].astSrc[nodeId].enType)
            {
                HI_ASSERT(pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num == 1);
                for (n = 0; n < pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num; n++)
                {
                    // Y
                    const uint8_t *srcData = (const uint8_t *)(uintptr_t)img->au64VirAddr[0];
                    HI_ASSERT(srcData);
                    for (j = 0; j < u32Height; j++)
                    {
                        if (memcpy_s(pu8PicAddr, u32Width * u32VarSize, srcData, u32Width * u32VarSize) != EOK)
                        {
                            HI_ASSERT(0);
                        }
                        pu8PicAddr += u32Stride;
                        srcData += img->au32Stride[0];
                    }
                    // UV
                    srcData = (const uint8_t *)(uintptr_t)img->au64VirAddr[1];
                    HI_ASSERT(srcData);
                    for (j = 0; j < u32Height / 2; j++)
                    { // 2: 1/2Height
                        if (memcpy_s(pu8PicAddr, u32Width * u32VarSize, srcData, u32Width * u32VarSize) != EOK)
                        {
                            HI_ASSERT(0);
                        }
                        pu8PicAddr += u32Stride;
                        srcData += img->au32Stride[1];
                    }
                }
            }
            else if (SVP_BLOB_TYPE_YVU422SP == pstNnieParam->astSegData[segId].astSrc[nodeId].enType)
            {
                HI_ASSERT(0);
            }
            else
            {
                for (n = 0; n < pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num; n++)
                {
                    for (i = 0; i < u32Chn; i++)
                    {
                        const uint8_t *srcData = (const uint8_t *)(uintptr_t)img->au64VirAddr[i];
                        HI_ASSERT(srcData);
                        for (j = 0; j < u32Height; j++)
                        {
                            // if (memset_s(srcData, u32Width * u32VarSize, 1, u32Width * u32VarSize) != EOK)
                            // {
                            //     HI_ASSERT(0);
                            // }
                            if (memcpy_s(pu8PicAddr, u32Width * u32VarSize, srcData, u32Width * u32VarSize) != EOK)
                            {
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
                                       pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num * u32Chn * u32Height * u32Stride);
        }

        return HI_SUCCESS;
    }

    /* function : NNIE Forward */
    static HI_S32 SAMPLE_SVP_NNIE_Forward(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
                                          SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S *pstInputDataIdx,
                                          SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S *pstProcSegIdx, HI_BOOL bInstant)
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

        for (i = 0; i < pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].u32DstNum; i++)
        {
            if (pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].enType == SVP_BLOB_TYPE_SEQ_S32)
            {
                for (j = 0; j < pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num; j++)
                {
                    u32TotalStepNum += *(SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U32,
                                                                            pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stSeq.u64VirAddrStep) +
                                         j);
                }
                SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                                           SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                                                                              pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                                           u32TotalStepNum * pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
            }
            else
            {
                SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                                           SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                                                                              pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                                           pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num *
                                               pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Chn *
                                               pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Height *
                                               pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
            }
        }

        /* set input blob according to node name */
        if (pstInputDataIdx->u32SegIdx != pstProcSegIdx->u32SegIdx)
        {
            for (i = 0; i < pstNnieParam->pstModel->astSeg[pstProcSegIdx->u32SegIdx].u16SrcNum; i++)
            {
                for (j = 0; j < pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].u16DstNum; j++)
                {
                    if (strncmp(pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].astDstNode[j].szName,
                                pstNnieParam->pstModel->astSeg[pstProcSegIdx->u32SegIdx].astSrcNode[i].szName,
                                SVP_NNIE_NODE_NAME_LEN) == 0)
                    {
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

        /* NNIE_Forward */
        s32Ret = HI_MPI_SVP_NNIE_Forward(&hSvpNnieHandle,
                                         pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astSrc,
                                         pstNnieParam->pstModel, pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst,
                                         &pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx], bInstant);
        SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                  "Error,HI_MPI_SVP_NNIE_Forward failed!\n");

        if (bInstant)
        {
            /* Wait NNIE finish */
            while (HI_ERR_SVP_NNIE_QUERY_TIMEOUT == (s32Ret =
                                                         HI_MPI_SVP_NNIE_Query(pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].enNnieId,
                                                                               hSvpNnieHandle, &bFinish, HI_TRUE)))
            {
                usleep(USLEEP_TIME);
                SAMPLE_SVP_TRACE(SAMPLE_SVP_ERR_LEVEL_INFO,
                                 "HI_MPI_SVP_NNIE_Query Query timeout!\n");
            }
        }
        u32TotalStepNum = 0;

        for (i = 0; i < pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].u32DstNum; i++)
        {
            if (SVP_BLOB_TYPE_SEQ_S32 == pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].enType)
            {
                for (j = 0; j < pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num; j++)
                {
                    u32TotalStepNum += *(SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U32,
                                                                            pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stSeq.u64VirAddrStep) +
                                         j);
                }
                SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                                           SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                                                                              pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                                           u32TotalStepNum * pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
            }
            else
            {
                SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                                           SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                                                                              pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                                           pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num *
                                               pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Chn *
                                               pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Height *
                                               pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
            }
        }

        return s32Ret;
    }
    /* function : Resnet software deinit */
    static HI_S32 SAMPLE_SVP_NNIE_Resnet_SoftwareDeinit(SAMPLE_SVP_NNIE_Resnet_SOFTWARE_PARAM_S *pstSoftWareParam)
    {
        HI_S32 s32Ret = HI_SUCCESS;
        SAMPLE_SVP_CHECK_EXPR_RET(pstSoftWareParam == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                  "Error, pstSoftWareParam can't be NULL!\n");
        if ((pstSoftWareParam->stPriorBoxTmpBuf.u64PhyAddr != 0) && (pstSoftWareParam->stPriorBoxTmpBuf.u64VirAddr != 0))
        {
            SAMPLE_SVP_MMZ_FREE(pstSoftWareParam->stPriorBoxTmpBuf.u64PhyAddr,
                                pstSoftWareParam->stPriorBoxTmpBuf.u64VirAddr);
            pstSoftWareParam->stPriorBoxTmpBuf.u64PhyAddr = 0;
            pstSoftWareParam->stPriorBoxTmpBuf.u64VirAddr = 0;
        }
        return s32Ret;
    }

    /* function : Resnet Deinit */
    HI_S32 SAMPLE_SVP_NNIE_Resnet_Deinit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
                                      SAMPLE_SVP_NNIE_Resnet_SOFTWARE_PARAM_S *pstSoftWareParam, SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel)
    {
        HI_S32 s32Ret = HI_SUCCESS;
        /* hardware deinit */
        if (pstNnieParam != NULL)
        {
            s32Ret = SAMPLE_COMM_SVP_NNIE_ParamDeinit(pstNnieParam);
            SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                        "Error,SAMPLE_COMM_SVP_NNIE_ParamDeinit failed!\n");
        }
        /* software deinit */
        if (pstSoftWareParam != NULL)
        {
            s32Ret = SAMPLE_SVP_NNIE_Resnet_SoftwareDeinit(pstSoftWareParam);
            SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                        "Error,SAMPLE_SVP_NNIE_Resnet_SoftwareDeinit failed!\n");
        }
        /* model deinit */
        if (pstNnieModel != NULL)
        {
            s32Ret = SAMPLE_COMM_SVP_NNIE_UnloadModel(pstNnieModel);
            SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                        "Error,SAMPLE_COMM_SVP_NNIE_UnloadModel failed!\n");
        }
        return s32Ret;
    }
    /* function : print report result */
    static HI_S32 SAMPLE_SVP_NNIE_PrintReportResult(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam)
    {
        HI_U32 u32SegNum = pstNnieParam->pstModel->u32NetSegNum;
        HI_U32 i = 0, j = 0, k = 0, n = 0;
        HI_U32 u32SegIdx = 0, u32NodeIdx = 0;
        HI_S32 s32Ret = HI_SUCCESS;
        HI_CHAR acReportFileName[SAMPLE_SVP_NNIE_REPORT_NAME_LENGTH] = {'\0'};
        FILE *fp = NULL;
        HI_U32 *pu32StepAddr = NULL;
        HI_S32 *ps32ResultAddr = NULL;
        HI_U32 u32Height = 0, u32Width = 0, u32Chn = 0, u32Stride = 0, u32Dim = 0;

        for (u32SegIdx = 0; u32SegIdx < u32SegNum; u32SegIdx++)
        {
            for (u32NodeIdx = 0; u32NodeIdx < pstNnieParam->pstModel->astSeg[u32SegIdx].u16DstNum; u32NodeIdx++)
            {
                s32Ret = snprintf_s(acReportFileName, SAMPLE_SVP_NNIE_REPORT_NAME_LENGTH,
                                    SAMPLE_SVP_NNIE_REPORT_NAME_LENGTH - 1, "seg%d_layer%d_output%d_inst.linear.hex", u32SegIdx,
                                    pstNnieParam->pstModel->astSeg[u32SegIdx].astDstNode[u32NodeIdx].u32NodeId, 0);
                SAMPLE_SVP_CHECK_EXPR_RET(s32Ret < 0, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                          "Error,create file name failed!\n");

                fp = fopen(acReportFileName, "w");
                SAMPLE_SVP_CHECK_EXPR_RET(fp == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                          "Error,open file failed!\n");

                int l = 0;
                if (SVP_BLOB_TYPE_SEQ_S32 == pstNnieParam->astSegData[u32SegIdx].astDst[u32NodeIdx].enType)
                {
                    u32Dim = pstNnieParam->astSegData[u32SegIdx].astDst[u32NodeIdx].unShape.stSeq.u32Dim;
                    u32Stride = pstNnieParam->astSegData[u32SegIdx].astDst[u32NodeIdx].u32Stride;
                    pu32StepAddr = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U32,
                                                                      pstNnieParam->astSegData[u32SegIdx].astDst[u32NodeIdx].unShape.stSeq.u64VirAddrStep);
                    ps32ResultAddr = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32,
                                                                        pstNnieParam->astSegData[u32SegIdx].astDst[u32NodeIdx].u64VirAddr);

                    for (n = 0; n < pstNnieParam->astSegData[u32SegIdx].astDst[u32NodeIdx].u32Num; n++)
                    {
                        for (i = 0; i < *(pu32StepAddr + n); i++)
                        {
                            for (j = 0; j < u32Dim; j++)
                            {
                                yaw_pitch_ptr[l] = (HI_FLOAT)(*(ps32ResultAddr + j)) / 4096;
                                l++;
                                SAMPLE_PRT("%f\n", (HI_FLOAT)(*(ps32ResultAddr + j)) / 4096);
                                s32Ret = fprintf(fp, "%d\n", *(ps32ResultAddr + j));
                                SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret < 0, PRINT_FAIL, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                                           "Error,write report result file failed!\n");
                            }
                            ps32ResultAddr += u32Stride / sizeof(HI_U32);
                        }
                    }
                }
                else
                {
                    u32Height = pstNnieParam->astSegData[u32SegIdx].astDst[u32NodeIdx].unShape.stWhc.u32Height;
                    u32Width = pstNnieParam->astSegData[u32SegIdx].astDst[u32NodeIdx].unShape.stWhc.u32Width;
                    u32Chn = pstNnieParam->astSegData[u32SegIdx].astDst[u32NodeIdx].unShape.stWhc.u32Chn;
                    u32Stride = pstNnieParam->astSegData[u32SegIdx].astDst[u32NodeIdx].u32Stride;
                    ps32ResultAddr = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32,
                                                                        pstNnieParam->astSegData[u32SegIdx].astDst[u32NodeIdx].u64VirAddr);

                    l = 0;
                    for (n = 0; n < pstNnieParam->astSegData[u32SegIdx].astDst[u32NodeIdx].u32Num; n++)
                    {
                        for (i = 0; i < u32Chn; i++)
                        {
                            for (j = 0; j < u32Height; j++)
                            {
                                for (k = 0; k < u32Width; k++)
                                {
                                    yaw_pitch_ptr[l] = (HI_FLOAT)(*(ps32ResultAddr + k)) / 4096;
                                    l += 1;
                                    SAMPLE_PRT("%f\n", (HI_FLOAT)(*(ps32ResultAddr + k)) / 4096);
                                    s32Ret = fprintf(fp, "%08x\n", *(ps32ResultAddr + k));
                                    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret < 0, PRINT_FAIL, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                                               "Error,write report result file failed!\n");
                                }
                                ps32ResultAddr += u32Stride / sizeof(HI_U32);
                            }
                        }
                    }
                }
                (HI_VOID) fclose(fp);
            }
        }
        return HI_SUCCESS;

    PRINT_FAIL:
        (HI_VOID) fclose(fp);
        return HI_FAILURE;
    }

    /* function : calculation yuv image */
    int ResnetCalImg(SAMPLE_SVP_NNIE_CFG_S *self,
                  const IVE_IMAGE_S *img, HI_FLOAT *yaw_pitch)
    {
        SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = {0};
        SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S stProcSegIdx = {0};
        HI_S32 s32Ret;

        yaw_pitch_ptr = yaw_pitch;

        // Fill src data
        self->pszPic = NULL;
        stInputDataIdx.u32SegIdx = 0;
        stInputDataIdx.u32NodeIdx = 0;

        s32Ret = FillNnieByImg(self, &g_stResnetNnieParam, 0, 0, img);
        SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Resnet_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                   "Error,SAMPLE_SVP_NNIE_FillSrcData failed!\n");
        // NNIE process(process the 0-th segment)
        stProcSegIdx.u32SegIdx = 0;
        s32Ret = SAMPLE_SVP_NNIE_Forward(&g_stResnetNnieParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
        SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Resnet_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                   "Error,SAMPLE_SVP_NNIE_Forward failed!\n");
        s32Ret = SAMPLE_SVP_NNIE_PrintReportResult(&g_stResnetNnieParam);
        SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Resnet_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                   "Error,SAMPLE_PRINT_RESULT failed!\n");
        return 0;
    Resnet_FAIL_0:
        return -1;
        //     SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = {0};
        //     SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S stProcSegIdx = {0};
        //     HI_S32 s32Ret;

        //     HI_FLOAT f32PrintResultThresh = 0.8f;

        //     // Fill src data
        //     self->pszPic = NULL;
        //     stInputDataIdx.u32SegIdx = 0;
        //     stInputDataIdx.u32NodeIdx = 0;

        //     s32Ret = FillNnieByImg(self, &g_stResnetNnieParam, 0, 0, img);
        //     SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Resnet_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        //                                "Error,SAMPLE_SVP_NNIE_FillSrcData failed!\n");

        //     // NNIE process(process the 0-th segment)
        //     stProcSegIdx.u32SegIdx = 0;
        //     s32Ret = SAMPLE_SVP_NNIE_Forward(&g_stResnetNnieParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
        //     SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Resnet_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        //                                "Error,SAMPLE_SVP_NNIE_Forward failed!\n");

        //     s32Ret = SAMPLE_SVP_NNIE_Resnet_GetResult(&g_stResnetNnieParam, &g_stResnetSoftwareParam);
        //     SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, Resnet_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        //                                "Error,SAMPLE_SVP_NNIE_Resnet_GetResult failed!\n");

        //     SAMPLE_SVP_TRACE_INFO("Resnet result:\n");
        //     (void)SAMPLE_SVP_NNIE_Detection_PrintResult(&g_stResnetSoftwareParam.stDstScore, &g_stResnetSoftwareParam.stDstRoi,
        //                                                 &g_stResnetSoftwareParam.stClassRoiNum, f32PrintResultThresh);

        //     return 0;

        // Resnet_FAIL_0:
        //     SAMPLE_SVP_NNIE_Resnet_Deinit(&g_stResnetNnieParam, &g_stResnetSoftwareParam, &g_stResnetModel);
        //     SAMPLE_COMM_SVP_CheckSysExit();
        //     return -1;
    }

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
