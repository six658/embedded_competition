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

    anchor_w_h anchor_grids[3][3] = {{{10.0f, 13.0f}, {16.0f, 30.0f}, {33.0f, 23.0f}}, // small yolo layer 层 anchor

                                     {{30.0f, 61.0f}, {62.0f, 45.0f}, {59.0f, 119.0f}}, // middle yolo layer 层 anchor

                                     {{116.0f, 90.0f}, {156.0f, 198.0f}, {373.0f, 326.0f}}}; // large yolo layer 层 anchor

    float strides[3] = {8.0f, 16.0f, 32.0f}; // 每个 yolo 层，grid 大小，与上面顺序对应

    int map_size[3] = {80, 40, 20}; // 每个 yolo 层，feature map size 大小，与上面顺序对应

#define MAX_CLASSES 6
    char classname[1][20] = {
        {"Electric_bike"},
    };

    float sigmoid(float x)
    {
        return (1.0f / ((float)exp((double)(-x)) + 1.0f));
    }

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
    /**
     * @brief YOLOv2模型的NNIE参数结构体实例
     *
     * 该结构体包含了YOLOv2模型的所有必要参数，用于神经网络推理引擎(NNIE)的配置。
     */
    static SAMPLE_SVP_NNIE_PARAM_S g_stYolov2NnieParam = {0}; // 包含yolov2模型参数
    static SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S g_stYolov2SoftwareParam = {0};

    /*
     * 函数：Cnn software参数初始化
     * function : Cnn software parameter init
     */
    static HI_S32 SampleSvpNnieCnnSoftwareParaInit(SAMPLE_SVP_NNIE_CFG_S *pstNnieCfg,
                                                   SAMPLE_SVP_NNIE_PARAM_S *pstCnnPara, SAMPLE_SVP_NNIE_CNN_SOFTWARE_PARAM_S *pstCnnSoftWarePara)
    {
        HI_U32 u32GetTopNMemSize;
        HI_U32 u32GetTopBufSize;
        HI_U32 u32GetTopFrameSize;
        HI_U32 u32TotalSize;
        HI_U32 u32ClassNum = pstCnnPara->pstModel->astSeg[0].astDstNode[0].unShape.stWhc.u32Width;
        HI_U64 u64PhyAddr = 0;
        HI_U8 *pu8VirAddr = NULL;
        HI_S32 s32Ret;

        /*
         * 获取内存大小
         * Get mem size
         */
        u32GetTopFrameSize = pstCnnSoftWarePara->u32TopN * sizeof(SAMPLE_SVP_NNIE_CNN_GETTOPN_UNIT_S);
        u32GetTopNMemSize = SAMPLE_SVP_NNIE_ALIGN16(u32GetTopFrameSize) * pstNnieCfg->u32MaxInputNum;
        u32GetTopBufSize = u32ClassNum * sizeof(SAMPLE_SVP_NNIE_CNN_GETTOPN_UNIT_S);
        u32TotalSize = u32GetTopNMemSize + u32GetTopBufSize;

        /*
         * 在用户态分配MMZ内存
         * Malloc memory in user mode
         */
        s32Ret = SAMPLE_COMM_SVP_MallocMem("SAMPLE_CNN_INIT", NULL, (HI_U64 *)&u64PhyAddr,
                                           (void **)&pu8VirAddr, u32TotalSize);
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
    static HI_S32 SampleSvpNnieCnnSoftwareDeinit(SAMPLE_SVP_NNIE_CNN_SOFTWARE_PARAM_S *pstCnnSoftWarePara)
    {
        HI_S32 s32Ret = HI_SUCCESS;
        SAMPLE_SVP_CHECK_EXPR_RET(pstCnnSoftWarePara == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                  "Error, pstCnnSoftWarePara can't be NULL!\n");
        if (pstCnnSoftWarePara->stGetTopN.u64PhyAddr != 0 && pstCnnSoftWarePara->stGetTopN.u64VirAddr != 0)
        {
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
                                         SAMPLE_SVP_NNIE_CNN_SOFTWARE_PARAM_S *pstSoftWareParam, SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel)
    {
        HI_S32 s32Ret = HI_SUCCESS;
        /*
         * SAMPLE_SVP_NNIE_PARAM_S参数去初始化
         * Hardware param deinit
         */
        if (pstNnieParam != NULL)
        {
            s32Ret = SAMPLE_COMM_SVP_NNIE_ParamDeinit(pstNnieParam);
            SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                        "Error,SAMPLE_COMM_SVP_NNIE_ParamDeinit failed!\n");
        }
        /*
         * SAMPLE_SVP_NNIE_CNN_SOFTWARE_PARAM_S参数去初始化
         * Software param deinit
         */
        if (pstSoftWareParam != NULL)
        {
            s32Ret = SampleSvpNnieCnnSoftwareDeinit(pstSoftWareParam);
            SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                        "Error,SampleSvpNnieCnnSoftwareDeinit failed!\n");
        }
        /*
         * SAMPLE_SVP_NNIE_MODEL_S参数去初始化
         * Model deinit
         */
        if (pstNnieModel != NULL)
        {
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
    static HI_S32 SampleSvpNnieCnnParamInit(SAMPLE_SVP_NNIE_CFG_S *pstNnieCfg,
                                            SAMPLE_SVP_NNIE_PARAM_S *pstCnnPara, SAMPLE_SVP_NNIE_CNN_SOFTWARE_PARAM_S *pstCnnSoftWarePara)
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
        if (pstCnnSoftWarePara != NULL)
        {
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

    int CnnCreate(SAMPLE_SVP_NNIE_CFG_S **model, const char *modelFile) // 主函数8 支线1.2  modelFile为.wk文件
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
        /*
         * 设置配置参数
         * Set configuration parameter
         */
        self->pszPic = NULL;
        self->u32MaxInputNum = u32PicNum; // max input image num in each batch
        self->u32MaxRoiNum = 0;
        self->aenNnieCoreId[0] = SVP_NNIE_ID_0; // set NNIE core
        g_stCnnSoftwareParam.u32TopN = 5;       // 5: value of the u32TopN

        /*
         * 加载CNN模型
         * Load cnn model
         */
        SAMPLE_SVP_TRACE_INFO("Cnn Load model!\n");
        s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel((char *)modelFile, &g_stCnnModel); // 支线1.21       g_st全是全局变量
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
        g_stCnnNnieParam.pstModel = &g_stCnnModel.stModel; // g_stCnnModel.stmodel是模型

        s32Ret = SampleSvpNnieCnnParamInit(self, &g_stCnnNnieParam, &g_stCnnSoftwareParam); // g_stCnnSoftwareParam是全局变量
        SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, CNN_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                   "Error,SampleSvpNnieCnnParamInit failed!\n");

        /*
         * 模型关键数据
         * Model important information
         */
        SAMPLE_PRT("model={ type=%x, frmNum=%u, chnNum=%u, w=%u, h=%u, stride=%u }\n", // model={ type=2, frmNum=1, chnNum=3, w=224, h=224, stride=224 }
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

    static HI_S32 FillNnieByImg(SAMPLE_SVP_NNIE_CFG_S *pstNnieCfg,
                                SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, int segId, int nodeId, const IVE_IMAGE_S *img)
    {
        // YUV420SP是一种半平面（Semi-Planar）格式，其特点如下：对比rbg少了50%的存储，但是色彩精度降低，H.264、H.265 等视频压缩标准中广泛使用 YUV420SP 格式
        //  Y 平面：存储亮度信息，每个像素一个字节。
        //  UV 平面：存储色度信息，每两个像素共享一组 UV 值。
        // 根据 pstNnieParam->astSegData[segId].astSrc[nodeId].enType 提供的数据类型，将输入图像 img 以该类型读入 NNIE（神经网络推理引擎）中。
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
            SVP_BLOB_TYPE_YVU422SP >= pstNnieParam->astSegData[segId].astSrc[nodeId].enType)
        {
            u32VarSize = sizeof(HI_U8);
        }
        else
        {
            u32VarSize = sizeof(HI_U32);
        }
        // printf("\r\nRunning FillNnieByImg\r\nsegID = %d,nodeID = %d\r\n",segId,nodeId);// ID都为0
        // SVP_BLOB_TYPE_U8 = 0x01 ,SVP_BLOB_TYPE_YVU422SP = 0x03,SVP_BLOB_TYPE_YVU422SP = 0x05,SVP_BLOB_TYPE_YVU420SP = 0x02
        // SVP_BLOB_TYPE_YVU420SP = 0x02，也就是半平面格式读入img
        // printf("Data type: 0x%02X\n", pstNnieParam->astSegData[segId].astSrc[nodeId].enType);  //02 就是type

        /*
         * 填充源数据
         * Fill src data
         */
        // printf("\r\npstNnieParam->astSegData[segId].astSrc[nodeId].enType = %d",pstNnieParam->astSegData[segId].astSrc[nodeId].enType);
        // model.base={ enType=2, u32Num=1, u32Chn=3, u32Width=640, u32Height=384, u32Stride=640 }
        if (SVP_BLOB_TYPE_SEQ_S32 == pstNnieParam->astSegData[segId].astSrc[nodeId].enType)
        { // 5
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
            { // 2
                HI_ASSERT(pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num == 1);
                for (n = 0; n < pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num; n++)
                {
                    // Y
                    const uint8_t *srcData = (const uint8_t *)(uintptr_t)img->au64VirAddr[0]; // 问题：img是以什么格式读入的
                    HI_ASSERT(srcData);
                    for (j = 0; j < u32Height; j++)
                    { // u32Height=384 ,u32Width=640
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
            { // 3
                HI_ASSERT(0);
            }
            else
            { // 1
                for (n = 0; n < pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num; n++)
                {
                    printf("\r\nn = %d", n);
                    for (i = 0; i < u32Chn; i++)
                    {
                        printf("\r\ni = %d", i); //=2就没了？
                        const uint8_t *srcData = (const uint8_t *)(uintptr_t)img->au64VirAddr[i];
                        HI_ASSERT(srcData);
                        for (j = 0; j < u32Height; j++)
                        {
                            printf("\r\nj = %d", j);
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

    void CnnFetchRes(SVP_BLOB_S *pstGetTopN, HI_U32 u32TopN, RecogNumInfo resBuf[], int resSize, int *resLen)
    {
        HI_ASSERT(pstGetTopN);
        HI_U32 i;
        HI_U32 j = 0;
        HI_U32 *pu32Tmp = NULL;
        HI_U32 u32Stride = pstGetTopN->u32Stride;
        if (memset_s(resBuf, resSize * sizeof(resBuf[0]), 0x00, resSize * sizeof(resBuf[0])) != EOK)
        {
            HI_ASSERT(0);
        }

        int resId = 0;
        pu32Tmp = (HI_U32 *)((HI_UL)pstGetTopN->u64VirAddr + j * u32Stride);
        for (i = 0; i < u32TopN * 2 && resId < resSize; i += 2, resId++)
        { // 2: u32TopN*2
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
                                          SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S *pstInputDataIdx,
                                          SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S *pstProcSegIdx, HI_BOOL bInstant)
    // pstNnieParam包含模型参数和img在引擎中的位置 pstProcSegIdx->u32SegIdx=0 pstInputDataIdx->u32SegIdx=0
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

        /*
         * 根据节点名称设置输入blob
         * Set input blob according to node name
         */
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

        if (bInstant)
        {
            /*
             * 查询任务是否完成
             * Query whether the task is completed
             */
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

    /*
     * 对一帧图像进行推理
     * Calculate a frame of image
     */
    int CnnCalImg(SAMPLE_SVP_NNIE_CFG_S *self,
                  const IVE_IMAGE_S *img, RecogNumInfo resBuf[], int resSize, int *resLen)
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
        // printf("\r\nRunning cnnCalImg\r\n");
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
    static HI_S32 SampleSvpNnieYolov2SoftwareInit(SAMPLE_SVP_NNIE_CFG_S *pstCfg,
                                                  SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S *pstSoftWareParam)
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
        HI_U8 *pu8VirAddr = NULL;

        pstSoftWareParam->u32OriImHeight = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Height;
        pstSoftWareParam->u32OriImWidth = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Width;
        pstSoftWareParam->u32BboxNumEachGrid = 5; // 5: 2BboxNumEachGrid
        pstSoftWareParam->u32ClassNum = 1;        // 5: class number
        pstSoftWareParam->u32GridNumHeight = 12;  // 12: GridNumHeight
        pstSoftWareParam->u32GridNumWidth = 20;   // 20: GridNumWidth
        pstSoftWareParam->u32NmsThresh = (HI_U32)(0.3f * SAMPLE_SVP_NNIE_QUANT_BASE);
        pstSoftWareParam->u32ConfThresh = (HI_U32)(0.25f * SAMPLE_SVP_NNIE_QUANT_BASE);
        pstSoftWareParam->u32MaxRoiNum = 10;                  // 10: MaxRoiNum
        pstSoftWareParam->af32Bias[0] = 0.52;                 // 0.52: af32Bias[0] value
        pstSoftWareParam->af32Bias[1] = 0.61;                 // 0.61: af32Bias[1] value
        pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_2] = 1.05; // 1.05: af32Bias[ARRAY_SUBSCRIPT_2] value
        pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_3] = 1.12; // 1.12: af32Bias[ARRAY_SUBSCRIPT_3] value
        pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_4] = 1.85; // 1.85: af32Bias[ARRAY_SUBSCRIPT_4] value
        pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_5] = 2.05; // 2.05: af32Bias[ARRAY_SUBSCRIPT_5] value
        pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_6] = 4.63; // 4.63: af32Bias[ARRAY_SUBSCRIPT_6] value
        pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_7] = 4.49; // 4.49: af32Bias[ARRAY_SUBSCRIPT_7] value
        pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_8] = 7.15; // 7.15: af32Bias[ARRAY_SUBSCRIPT_8] value
        pstSoftWareParam->af32Bias[ARRAY_SUBSCRIPT_9] = 7.56; // 7.56: af32Bias[ARRAY_SUBSCRIPT_9] value

        /*
         * 申请辅助内存空间
         * Malloc assist buffer memory
         */
        u32ClassNum = pstSoftWareParam->u32ClassNum + 1;
        u32BboxNum = pstSoftWareParam->u32BboxNumEachGrid * pstSoftWareParam->u32GridNumHeight *
                     pstSoftWareParam->u32GridNumWidth;
        u32TmpBufTotalSize = SAMPLE_SVP_NNIE_Yolov2_GetResultTmpBuf(pstSoftWareParam);
        u32DstRoiSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * u32BboxNum * sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
        u32DstScoreSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * u32BboxNum * sizeof(HI_U32));
        u32ClassRoiNumSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
        u32TotalSize = u32TotalSize + u32DstRoiSize + u32DstScoreSize + u32ClassRoiNumSize + u32TmpBufTotalSize;
        s32Ret = SAMPLE_COMM_SVP_MallocCached("SAMPLE_YOLOV2_INIT", NULL, (HI_U64 *)&u64PhyAddr,
                                              (void **)&pu8VirAddr, u32TotalSize);
        SAMPLE_SVP_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                  "Error,Malloc memory failed!\n");
        memset_s(pu8VirAddr, u32TotalSize, 0, u32TotalSize);
        SAMPLE_COMM_SVP_FlushCache(u64PhyAddr, (void *)pu8VirAddr, u32TotalSize);

        /*
         * 设置每个tmp buffer地址
         * Set each tmp buffer addr
         */
        pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr = u64PhyAddr;
        pstSoftWareParam->stGetResultTmpBuf.u64VirAddr = (HI_U64)((HI_UL)pu8VirAddr);

        /*
         * 设置结果blob
         * Set result blob
         */
        pstSoftWareParam->stDstRoi.enType = SVP_BLOB_TYPE_S32;
        pstSoftWareParam->stDstRoi.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize;
        pstSoftWareParam->stDstRoi.u64VirAddr = (HI_U64)((HI_UL)pu8VirAddr + u32TmpBufTotalSize);
        pstSoftWareParam->stDstRoi.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum *
                                                                       u32BboxNum * sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
        pstSoftWareParam->stDstRoi.u32Num = 1;
        pstSoftWareParam->stDstRoi.unShape.stWhc.u32Chn = 1;
        pstSoftWareParam->stDstRoi.unShape.stWhc.u32Height = 1;
        pstSoftWareParam->stDstRoi.unShape.stWhc.u32Width = u32ClassNum *
                                                            u32BboxNum * SAMPLE_SVP_NNIE_COORDI_NUM;

        pstSoftWareParam->stDstScore.enType = SVP_BLOB_TYPE_S32;
        pstSoftWareParam->stDstScore.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize;
        pstSoftWareParam->stDstScore.u64VirAddr = (HI_U64)((HI_UL)pu8VirAddr + u32TmpBufTotalSize + u32DstRoiSize);
        pstSoftWareParam->stDstScore.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * u32BboxNum * sizeof(HI_U32));
        pstSoftWareParam->stDstScore.u32Num = 1;
        pstSoftWareParam->stDstScore.unShape.stWhc.u32Chn = 1;
        pstSoftWareParam->stDstScore.unShape.stWhc.u32Height = 1;
        pstSoftWareParam->stDstScore.unShape.stWhc.u32Width = u32ClassNum * u32BboxNum;

        pstSoftWareParam->stClassRoiNum.enType = SVP_BLOB_TYPE_S32;
        pstSoftWareParam->stClassRoiNum.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize +
                                                     u32DstRoiSize + u32DstScoreSize;
        pstSoftWareParam->stClassRoiNum.u64VirAddr = (HI_U64)((HI_UL)pu8VirAddr + u32TmpBufTotalSize +
                                                              u32DstRoiSize + u32DstScoreSize);
        pstSoftWareParam->stClassRoiNum.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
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
    static HI_S32 SampleSvpNnieYolov2SoftwareDeinit(SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S *pstSoftWareParam)
    {
        HI_S32 s32Ret = HI_SUCCESS;
        SAMPLE_SVP_CHECK_EXPR_RET(pstSoftWareParam == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                  "Error, pstSoftWareParam can't be NULL!\n");
        if (pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr != 0 && pstSoftWareParam->stGetResultTmpBuf.u64VirAddr != 0)
        {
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
                                            SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S *pstSoftWareParam, SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel)
    {
        HI_S32 s32Ret = HI_SUCCESS;
        /*
         * SAMPLE_SVP_NNIE_PARAM_S参数去初始化
         * Hardware param deinit
         */
        if (pstNnieParam != NULL)
        {
            s32Ret = SAMPLE_COMM_SVP_NNIE_ParamDeinit(pstNnieParam);
            SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                        "Error,SAMPLE_COMM_SVP_NNIE_ParamDeinit failed!\n");
        }
        /*
         * SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S参数去初始化
         * Software deinit
         */
        if (pstSoftWareParam != NULL)
        {
            s32Ret = SampleSvpNnieYolov2SoftwareDeinit(pstSoftWareParam);
            SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                        "Error,SampleSvpNnieYolov2SoftwareDeinit failed!\n");
        }

        /*
         * SAMPLE_SVP_NNIE_MODEL_S参数去初始化
         * Model deinit
         */
        if (pstNnieModel != NULL)
        {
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
    static HI_S32 SampleSvpNnieYolov2ParamInit(SAMPLE_SVP_NNIE_CFG_S *pstCfg,
                                               SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S *pstSoftWareParam)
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
        s32Ret = SampleSvpNnieYolov2SoftwareInit(pstCfg, pstNnieParam,
                                                 pstSoftWareParam);
        SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                   "Error(%#x),SAMPLE_SVP_NNIE_Yolov1_SoftwareInit failed!\n", s32Ret);
        return s32Ret;
    INIT_FAIL_0:
        s32Ret = SampleSvpNnieYolov2Deinit(pstNnieParam, pstSoftWareParam, NULL);
        SAMPLE_SVP_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                  "Error(%#x),SAMPLE_SVP_NNIE_Yolov1_Deinit failed!\n", s32Ret);
        return HI_FAILURE;
    }

    /*
     * 函数：基于模型文件创建Yolov2模型
     * function : Creat Yolov2 model basad mode file
     */
    int Yolo2Create(SAMPLE_SVP_NNIE_CFG_S **model, const char *modelFile) // 支线1.32，主函数9
    {
        // g_stCnnNnieParam，g_stCnnSoftwareParam，g_stYolov2Model，g_stYolov2NnieParam是全局变量
        SAMPLE_SVP_NNIE_CFG_S *self;
        HI_U32 u32PicNum = 1;
        HI_S32 s32Ret;

        self = (SAMPLE_SVP_NNIE_CFG_S *)malloc(sizeof(*self));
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
        s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel((char *)modelFile, &g_stYolov2Model);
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
        g_stYolov2NnieParam.pstModel = &g_stYolov2Model.stModel; // stModel有物理和虚拟地址
        s32Ret = SampleSvpNnieYolov2ParamInit(self, &g_stYolov2NnieParam, &g_stYolov2SoftwareParam);
        SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                   "Error,SampleSvpNnieYolov2ParamInit failed!\n");

        /*
         * 模型关键数据
         * Model important information
         */
        SAMPLE_PRT("model.base={ type=%x, frmNum=%u, chnNum=%u, w=%u, h=%u, stride=%u }\n", // model.base={ enType=2, u32Num=1, u32Chn=3, u32Width=640, u32Height=384, u32Stride=640 }
                   g_stYolov2NnieParam.astSegData[0].astSrc[0].enType,
                   g_stYolov2NnieParam.astSegData[0].astSrc[0].u32Num,
                   g_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Chn,
                   g_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Width,
                   g_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Height,
                   g_stYolov2NnieParam.astSegData[0].astSrc[0].u32Stride);
        SAMPLE_PRT("model.soft={ class=%u, ori.w=%u, ori.h=%u, bnum=%u, \
        grid.w=%u, grid.h=%u, nmsThresh=%u, confThresh=%u, u32MaxRoiNum=%u }\n",
                   // model.soft={ class=1, ori.w=640, ori.h=384, bnum=5,grid.w=20, grid.h=12, nmsThresh=1228, confThresh=1024, u32MaxRoiNum=10 }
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
        SampleSvpNnieYolov2Deinit(&g_stYolov2NnieParam, &g_stYolov2SoftwareParam, &g_stYolov2Model);
        SAMPLE_COMM_SVP_CheckSysExit();
        free(self);
    }

    /*
     * 获取结果
     * Fetch result
     */
    static void Yolo2FetchRes(SVP_BLOB_S *pstDstScore, SVP_BLOB_S *pstDstRoi, SVP_BLOB_S *pstClassRoiNum,
                              DetectObjInfo resBuf[], int resSize, int *resLen)
    {
        HI_U32 i;
        HI_U32 j;
        HI_U32 u32RoiNumBias = 0;
        HI_U32 u32ScoreBias;
        HI_U32 u32BboxBias;
        HI_FLOAT f32Score;
        HI_S32 *ps32Score = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstScore->u64VirAddr);
        HI_S32 *ps32Roi = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstRoi->u64VirAddr);
        HI_S32 *ps32ClassRoiNum = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstClassRoiNum->u64VirAddr);
        HI_U32 u32ClassNum = pstClassRoiNum->unShape.stWhc.u32Width;

        HI_ASSERT(u32ClassNum == 2); // 2: the number of class
        HI_ASSERT(resSize > 0);
        int resId = 0;
        *resLen = 0;
        memset_s(resBuf, resSize * sizeof(resBuf[0]), 0x00, resSize * sizeof(resBuf[0]));

        u32RoiNumBias += ps32ClassRoiNum[0];
        for (i = 1; i < u32ClassNum; i++)
        {
            u32ScoreBias = u32RoiNumBias;
            u32BboxBias = u32RoiNumBias * SAMPLE_SVP_NNIE_COORDI_NUM;
            /*
             * 如果置信度分数大于结果阈值，则打印结果
             * If the confidence score greater than result threshold, the result will be printed
             */
            if ((HI_FLOAT)ps32Score[u32ScoreBias] / SAMPLE_SVP_NNIE_QUANT_BASE >=
                    THRESH_MIN &&
                ps32ClassRoiNum[i] != 0)
            {
            }
            for (j = 0; j < (HI_U32)ps32ClassRoiNum[i]; j++)
            {
                f32Score = (HI_FLOAT)ps32Score[u32ScoreBias + j] / SAMPLE_SVP_NNIE_QUANT_BASE;
                if (f32Score < THRESH_MIN)
                {
                    SAMPLE_PRT("f32Score:%.2f\n", f32Score);
                    break;
                }
                if (resId >= resSize)
                {
                    SAMPLE_PRT("yolo2 resBuf full\n");
                    break;
                }
                resBuf[resId].cls = 1; // class 1
                resBuf[resId].score = f32Score;

                RectBox *box = &resBuf[resId].box;
                box->xmin = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM];
                box->ymin = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + ARRAY_SUBSCRIPT_OFFSET_1];
                box->xmax = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + ARRAY_SUBSCRIPT_OFFSET_2];
                box->ymax = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + ARRAY_SUBSCRIPT_OFFSET_3];
                if (box->xmin >= box->xmax || box->ymin >= box->ymax)
                {
                    SAMPLE_PRT("yolo1_orig: {%d, %d, %d, %d}, %f, discard for coord ERR\n",
                               box->xmin, box->ymin, box->xmax, box->ymax, f32Score);
                }
                else
                {
                    resId++;
                }
            }
            u32RoiNumBias += ps32ClassRoiNum[i];
        }

        *resLen = resId;
    }

    //-------------------------------------空间换时间（当生成框较多时会爆内存，需重启机器，可以通过调节阈值和生成框的多少来实现较好的检测效果）------------------------------------
    // ================================================
    // 全局变量（用于NMS处理，需谨慎管理内存）
    // ================================================
    DetectObjInfo **all_indices = NULL; // 存储所有检测框的指针数组（按类别分组）
    float *box_areas = NULL;            // 缓存所有检测框的面积（避免重复计算）
    int *suppressed = NULL;             // 标记是否被抑制（0-保留，1-抑制）
    int global_capacity = 0;            // 全局数组容量（动态扩展）

    // 类别统计数组（用于NMS分组处理）
    int original_class_counts[MAX_CLASSES] = {0}; // 原始类别计数
    int class_offsets[MAX_CLASSES] = {0};         // 类别起始偏移量
    int class_counts[MAX_CLASSES] = {0};          // 填充计数器

    // ================================================
    // 初始化全局变量（按需动态扩展内存）
    // ================================================
    void init_global_variables(int capacity)
    {
        if (global_capacity < capacity)
        {
            // 释放旧内存（避免内存泄漏）
            free(all_indices);
            free(box_areas);
            free(suppressed);

            // 分配新内存（容量不足时扩容）
            all_indices = (DetectObjInfo **)malloc(capacity * sizeof(DetectObjInfo *));
            box_areas = (float *)malloc(capacity * sizeof(float));
            suppressed = (int *)calloc(capacity, sizeof(int));
            global_capacity = capacity;
        }
    }

    // ================================================
    // 重置统计数组（每次NMS前调用）
    // ================================================
    void reset_global_arrays()
    {
        memset(original_class_counts, 0, sizeof(original_class_counts));
        memset(class_offsets, 0, sizeof(class_offsets));
        memset(class_counts, 0, sizeof(class_counts));
    }

    // ================================================
    // 对象列表初始化（动态数组实现）
    // ================================================
    void ObjList_Init(ObjList *list, int capacity)
    {
        list->data = (DetectObjInfo *)malloc(capacity * sizeof(DetectObjInfo));
        list->size = 0;
        list->capacity = capacity;
    }

    // ================================================
    // 动态添加检测框（自动扩容）
    // ================================================
    void ObjList_Add(ObjList *list, int xmin, int ymin, int xmax, int ymax, int cls, float score)
    {
        if (list->size >= list->capacity)
        {
            // 容量不足时扩容50%（平衡内存与性能）
            int new_capacity = (int)(list->capacity * 1.5);
            DetectObjInfo *temp = (DetectObjInfo *)realloc(list->data, new_capacity * sizeof(DetectObjInfo));
            if (!temp)
            {
                fprintf(stderr, "Memory reallocation failed\n");
                exit(EXIT_FAILURE);
            }
            list->data = temp;
            list->capacity = new_capacity;
        }
        // 填充数据（坐标、类别、置信度）
        DetectObjInfo *data = &list->data[list->size++];
        data->cls = cls;
        data->score = score;
        data->box.xmin = xmin;
        data->box.ymin = ymin;
        data->box.xmax = xmax;
        data->box.ymax = ymax;
    }

    float calculate_iou_cached(DetectObjInfo box1, DetectObjInfo box2, float area1, float area2)
    {
        float inter_xmin = fmax(box1.box.xmin, box2.box.xmin);
        float inter_ymin = fmax(box1.box.ymin, box2.box.ymin);
        float inter_xmax = fmin(box1.box.xmax, box2.box.xmax);
        float inter_ymax = fmin(box1.box.ymax, box2.box.ymax);

        if (inter_xmin >= inter_xmax || inter_ymin >= inter_ymax)
        {
            return 0.0f;
        }

        float inter_area = (inter_xmax - inter_xmin) * (inter_ymax - inter_ymin);
        float union_area = area1 + area2 - inter_area;
        return inter_area / union_area;
    }

    int compare_by_score(const void *a, const void *b)
    {
        const DetectObjInfo *obj_a = (const DetectObjInfo *)a;
        const DetectObjInfo *obj_b = (const DetectObjInfo *)b;
        return (obj_b->score > obj_a->score) ? 1 : (obj_b->score < obj_a->score) ? -1
                                                                                 : 0;
    }

    // ================================================
    // 非极大值抑制（NMS）核心实现
    // ================================================
    void nms_by_class(ObjList *bbox_list, DetectObjInfo *resBuf, int *bbox_num, float iou_threshold, int num)
    {
        if (num <= 0)
        {
            *bbox_num = 0;
            return;
        }
        if (num == 1)
        { // 单个框直接返回
            *bbox_num = 1;
            resBuf[0] = bbox_list->data[0];
            return;
        }

        if (global_capacity < bbox_list->size)
        {
            init_global_variables(bbox_list->size);
        }

        reset_global_arrays();

        int total_indices = bbox_list->size;

        // 缓存所有边界框的面积
        for (int i = 0; i < bbox_list->size; i++)
        {
            box_areas[i] = (bbox_list->data[i].box.xmax - bbox_list->data[i].box.xmin) *
                           (bbox_list->data[i].box.ymax - bbox_list->data[i].box.ymin);
        }

        // 统计每个类别的边界框数量（保存原始计数）
        for (int i = 0; i < bbox_list->size; i++)
        {
            int cls = bbox_list->data[i].cls;
            if (cls >= 0 && cls < MAX_CLASSES)
            {
                original_class_counts[cls]++;
            }
        }

        // 计算每个类别的起始偏移量
        for (int cls = 0; cls < MAX_CLASSES; cls++)
        {
            class_offsets[cls] = (cls == 0) ? 0 : class_offsets[cls - 1] + original_class_counts[cls - 1];
            class_counts[cls] = 0; // 重置计数器，用于填充索引
        }

        // 填充索引数组（存储对象指针）
        for (int i = 0; i < bbox_list->size; i++)
        {
            int cls = bbox_list->data[i].cls;
            if (cls >= 0 && cls < MAX_CLASSES)
            {
                int offset = class_offsets[cls] + class_counts[cls]++;
                all_indices[offset] = &bbox_list->data[i];
            }
        }

        int result_count = 0;

        // 对每个类别执行 NMS
        for (int cls = 0; cls < MAX_CLASSES; cls++)
        {
            int count = original_class_counts[cls];
            if (count <= 1)
                continue;

            // 获取当前类别的指针数组段
            DetectObjInfo **indices = &all_indices[class_offsets[cls]];

            // 按置信度降序排序（直接使用对象指针）
            qsort(indices, count, sizeof(DetectObjInfo *), (int (*)(const void *, const void *))compare_by_score);

            // 筛选边界框
            for (int i = 0; i < count; i++)
            {
                DetectObjInfo *current = indices[i];
                if (suppressed[current - bbox_list->data])
                    continue;

                // 将保留的边界框移动到结果数组
                resBuf[result_count++] = *current;

                for (int j = i + 1; j < count; j++)
                {
                    DetectObjInfo *other = indices[j];
                    if (suppressed[other - bbox_list->data])
                        continue;

                    // 获取面积（通过索引计算）
                    int idx_current = current - bbox_list->data; // 计算当前框的原始索引
                    int idx_other = other - bbox_list->data;     // 计算其他框的原始索引
                    float area1 = box_areas[idx_current];
                    float area2 = box_areas[idx_other];

                    float iou = calculate_iou_cached(*current, *other, area1, area2);
                    if (iou >= iou_threshold)
                    {
                        suppressed[idx_other] = 1; // 标记为已抑制
                    }
                }
            }
        }

        // 更新结果数量
        *bbox_num = result_count;

        // 清除 suppressed 标记
        memset(suppressed, 0, bbox_list->size * sizeof(int));

        // 打印最终结果
        printf("Detected number of boxes: %d\n", result_count);
    }

    // 根据不同层返回物体置信度阈值(因为大中小物体在训练时的score是不一样的 -------对于效果调整很重要------)
    float thred(int layer)
    {
        if (layer == 0)
            return 0.34f; // 小物体层阈值
        else if (layer == 1)
            return 0.35f; // 中物体层阈值
        else
            return 0.40f; // 大物体层阈值
    }

    // 根据不同层返回类别置信度阈值 -------对于效果调整很重要------
    float thred2(int layer)
    {
        if (layer == 0)
            return 0.34f;
        else if (layer == 1)
            return 0.35f;
        else
            return 0.40f;
    }

    // YOLOv5 首先通过划分大、中、小三种不同尺度的网格层（Feature Map），分别用于检测大、中、小尺寸的目标。每个网格层会生成三种预定义的锚框（Anchor Box），这些锚框具有不同的宽高比例，以适应各种形状和大小的目标。然后，模型基于这些锚框对每个网格单元进行预测，生成边界框的坐标、物体置信度以及类别概率。
    // 接着，模型会对所有预测框进行筛选和优化：
    // 1、置信度过滤：通过设定物体置信度和类别置信度的阈值，过滤掉低置信度的预测框，保留高质量的候选框。
    // 2、边界框调整：利用锚框的初始尺寸和模型输出的偏移量，计算出最终的预测框位置和大小，并将其映射回原始图像的坐标系。
    // 3、非极大值抑制（NMS）：对重叠的预测框进行非极大值抑制，去除冗余框，确保每个目标只保留最优的检测结果。

    // ================================================
    // YOLOv5后处理主函数
    // ================================================
    static unsigned int yolov5__process(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, DetectObjInfo *resBuf, int *bbox_num)
    {
        HI_S32 Para_mum = 0;               // 每个网格单元的参数数量（坐标4 + 置信度1 + 类别数n）
        HI_S32 anchor_max = 0;             // 每层的锚框数量（通常为3）
        HI_S32 feature_length = 0;         // 特征图拉直后的长度（如80x80=6400）
        float anchor_w = 0.0f;             // 当前锚框的宽度
        float anchor_h = 0.0f;             // 当前锚框的高度
        int x = 0;                         // 当前网格单元的X坐标
        int y = 0;                         // 当前网格单元的Y坐标
        HI_S32 *output_addr = NULL;        // 推理结果数据地址
        float obj_conf = 0.0f;             // 当前预测框的物体置信度
        float cls_conf = 0.0f;             // 当前预测框的类别置信度
        float pred_x = 0.0f;               // 预测框中心点的X坐标
        float pred_y = 0.0f;               // 预测框中心点的Y坐标
        float pred_w = 0.0f;               // 预测框的宽度
        float pred_h = 0.0f;               // 预测框的高度
        float total_conf = 0.0f;           // 总置信度（物体置信度 × 类别置信度）
        unsigned int resltu_num = 0;       // 检测到的边界框总数
        int count_small = 0;               // 小目标计数
        int count_middle = 0;              // 中目标计数
        int count_large = 0;               // 大目标计数
        int limit_samll = 35;              // 小目标的最大检测数量限制
        int limit_middle = 20;             // 中目标的最大检测数量限制
        int limit_large = 5;               // 大目标的最大检测数量限制
        int max_bbox_num = 17;             // 最终输出的最大边界框数量  (博主试过最大20，大于会爆内存，你们可以修改内存代码作优化再试试)
        HI_S32 *inferred_data_addr = NULL; // 推理结果的首地址
        ObjList bbox_list;                 // 存储所有候选边界框的列表
        ObjList_Init(&bbox_list, 40);      // 初始化边界框列表，初始容量为40

        // 遍历YOLO的三层输出（大、中、小网格层），分别对应不同尺度的目标检测
        for (int yolo_layer_index = 0; yolo_layer_index < yolo_layer_num; yolo_layer_index++)
        {
            feature_length = pstNnieParam->astSegData[0].astDst[yolo_layer_index].unShape.stWhc.u32Width;              // 获取当前层特征图的拉直长度（如80x80=6400）/6400/1600/400
            Para_mum = pstNnieParam->astSegData[0].astDst[yolo_layer_index].unShape.stWhc.u32Height;                   // 获取每个网格单元的参数数量
            anchor_max = pstNnieParam->astSegData[0].astDst[yolo_layer_index].unShape.stWhc.u32Chn;                    // 获取当前层的锚框数量（通常是3）---在69行
            inferred_data_addr = (HI_S32 *)((HI_U8 *)pstNnieParam->astSegData[0].astDst[yolo_layer_index].u64VirAddr); // 获取当前层推理结果的首地址

            // 遍历当前层的所有锚框
            for (int anchor_index = 0; anchor_index < anchor_max; anchor_index++)
            {
                // 如果当前层的目标计数已达到限制，则停止处理该层
                if (yolo_layer_index == 0 && count_small >= limit_samll)
                    break;
                if (yolo_layer_index == 1 && count_middle >= limit_middle)
                    break;
                if (yolo_layer_index == 2 && count_large >= limit_large)
                    break;

                // 获取当前锚框的宽度和高度
                anchor_w = anchor_grids[yolo_layer_index][anchor_index].anchor_w;
                anchor_h = anchor_grids[yolo_layer_index][anchor_index].anchor_h;

                // 遍历当前层的所有特征点（即网格单元）
                for (int index = 0; index < feature_length; index++)
                {
                    // 如果当前层的目标计数已达到限制，则停止处理该层
                    if (yolo_layer_index == 0 && count_small >= limit_samll)
                        break;
                    if (yolo_layer_index == 1 && count_middle >= limit_middle)
                        break;
                    if (yolo_layer_index == 2 && count_large >= limit_large)
                        break;

                    // 计算当前特征点对应的网格单元坐标
                    y = index / map_size[yolo_layer_index]; // 网格单元的Y坐标
                    x = index % map_size[yolo_layer_index]; // 网格单元的X坐标

                    // 提取并归一化物体置信度
                    obj_conf = *(inferred_data_addr + anchor_index * feature_length * Para_mum + 4 * feature_length + index);
                    obj_conf = (obj_conf >= 0) ? (obj_conf / 4096.0f) : (obj_conf / 30000.0f);
                    obj_conf = sigmoid(obj_conf); // 使用sigmoid函数将置信度映射到[0, 1]

                    // 如果物体置信度低于阈值，则跳过该预测框
                    if (obj_conf <= thred(yolo_layer_index))
                        continue;

                    // 遍历所有类别，计算类别置信度和总置信度
                    for (int cls_index = 5; cls_index < Para_mum; cls_index++)
                    {
                        cls_conf = *(inferred_data_addr + anchor_index * feature_length * Para_mum + cls_index * feature_length + index) / 4096.0f;
                        cls_conf = sigmoid(cls_conf);     // 使用sigmoid函数将类别置信度映射到[0, 1]
                        total_conf = cls_conf * obj_conf; // 总置信度 = 物体置信度 × 类别置信度

                        // 对特定类别进行权重调整（例如cls_index == 5时降低置信度，这里可以根据模型输出种类的分数来调整***重要***）
                        if (cls_index == 5)
                            total_conf *= 0.9;

                        // 如果总置信度低于阈值，则跳过该类别
                        if (total_conf < thred2(yolo_layer_index))
                            continue;

                        // 提取并计算预测框的坐标和尺寸
                        pred_x = sigmoid(*(inferred_data_addr + anchor_index * feature_length * Para_mum + 0 * feature_length + index) / 4096.0f);
                        pred_y = sigmoid(*(inferred_data_addr + anchor_index * feature_length * Para_mum + 1 * feature_length + index) / 4096.0f);
                        pred_w = sigmoid(*(inferred_data_addr + anchor_index * feature_length * Para_mum + 2 * feature_length + index) / 4096.0f);
                        pred_h = sigmoid(*(inferred_data_addr + anchor_index * feature_length * Para_mum + 3 * feature_length + index) / 4096.0f);

                        // 将预测框坐标映射回原始图像空间
                        pred_x = (pred_x * 2.0f - 0.5f + (float)x) * strides[yolo_layer_index];
                        pred_y = (pred_y * 2.0f - 0.5f + (float)y) * strides[yolo_layer_index];
                        pred_w = pow(pred_w * 2.0f, 2) * anchor_w;
                        pred_h = pow(pred_h * 2.0f, 2) * anchor_h;

                        // 将预测框添加到候选列表中
                        ObjList_Add(&bbox_list,
                                    YOLO_MAX((pred_x - 0.5f * pred_w), 0.0f),    // 左上角X坐标
                                    YOLO_MAX((pred_y - 0.5f * pred_h), 0.0f),    // 左上角Y坐标
                                    YOLO_MIN((pred_x + 0.5f * pred_w), IMAGE_W), // 右下角X坐标
                                    YOLO_MIN((pred_y + 0.5f * pred_h), IMAGE_H), // 右下角Y坐标
                                    cls_index - 5,                               // 类别索引
                                    total_conf);                                 // 总置信度

                        resltu_num++; // 增加检测框计数

                        // 更新当前层的目标计数，并检查是否达到限制
                        if (yolo_layer_index == 0)
                        {
                            count_small++;
                            if (count_small >= limit_samll)
                                break;
                        }
                        else if (yolo_layer_index == 1)
                        {
                            count_middle++;
                            if (count_middle >= limit_middle)
                                break;
                        }
                        else
                        {
                            count_large++;
                            if (count_large >= limit_large)
                                break;
                        }
                    }
                }
            }
        }

        // 打印每层的目标计数信息（用于调整阈值）
        // printf("\r\n--------------------------------------------------------------------------------------\r\ncount_small = %d, count_middle = %d, count_large = %d", count_small, count_middle, count_large);

        // 非极大值抑制（NMS）：去除重叠的冗余框
        float iou_threshold = 0.5f;                                            // 设置IoU阈值
        nms_by_class(&bbox_list, resBuf, bbox_num, iou_threshold, resltu_num); // 调用NMS算法

        // 限制最终输出的最大边界框数量
        *bbox_num = (*bbox_num > max_bbox_num) ? max_bbox_num : *bbox_num;

        // 释放边界框列表的内存
        free(bbox_list.data);

        return 0; // 返回成功标志
    }

    int Yolo2CalImg(SAMPLE_SVP_NNIE_CFG_S *self,
                    const IVE_IMAGE_S *img, DetectObjInfo resBuf[], int resSize, int *resLen) // 主函数10  //yolov2模型， 图像， bbox，32最大框数detect max obj，*int
    {
        SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = {0};
        SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S stProcSegIdx = {0};
        HI_S32 s32Ret;
        yolo_result *output_result = NULL;
        /*
         * 填充源数据
         * Fill src data
         */
        self->pszPic = NULL;
        stInputDataIdx.u32SegIdx = 0;
        stInputDataIdx.u32NodeIdx = 0;
        s32Ret = FillNnieByImg(self, &g_stYolov2NnieParam, 0, 0, img); // 主函数11
        SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                   "Error, SAMPLE_SVP_NNIE_FillSrcData failed!\n");

        /*
         * NNIE推理(process the 0-th segment)
         * NNIE process(process the 0-th segment)
         */
        stProcSegIdx.u32SegIdx = 0;
        s32Ret = SAMPLE_SVP_NNIE_Forward(&g_stYolov2NnieParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
        SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
                                   "Error, SAMPLE_SVP_NNIE_Forward failed!\n");
        yolov5__process(&g_stYolov2NnieParam, resBuf, resLen);

        return 0;

    YOLOV2_FAIL_0:
        return -1;
    }

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
