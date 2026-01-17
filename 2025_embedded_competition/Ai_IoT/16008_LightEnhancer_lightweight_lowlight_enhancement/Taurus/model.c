#include <sys/time.h>

#include "arm_neon.h"
#include "hi_comm_svp.h"

#include "sample_comm.h"
#include "sample_comm_svp.h"

#include "model.h"
#include "nnie.h"
#include "utils.h"
#include "ive_img.h"

#ifdef __cplusplus
extern "C" {
#endif

#define USLEEP_TIME   100

static SAMPLE_SVP_NNIE_MODEL_S g_model = {0};
SAMPLE_SVP_NNIE_PARAM_S g_param = {0};
static SAMPLE_SVP_NNIE_CFG_S g_cfg = {0};

AI_RESULT_S g_aiResult = {0};

static HI_BOOL g_modelLoad = HI_FALSE;
static HI_BOOL g_nnieInitFlag = HI_FALSE;

HI_S32 g_modelInOutHeight = 480;
HI_S32 g_modelInOutWidth = 800;

extern HI_BOOL g_bGetFusionFrameReleaseFrameSignal;
extern HI_BOOL g_bIsInferenceFinished;


HI_S32 LoadModel()
{
    HI_S32 s32Ret;

    SAMPLE_SVP_TRACE_INFO("Enhance Load model!\n");
    s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel(MODEL_FILE_Enhance, &g_model);
    SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, SAMPLE_COMM_SVP_NNIE_LoadModel failed with %#x!\n", s32Ret);
    if(HI_SUCCESS == s32Ret)
        g_modelLoad = HI_TRUE;
    
    g_modelInOutWidth = g_model.stModel.astSeg[0].astSrcNode[0].unShape.stWhc.u32Width;
    g_modelInOutHeight = g_model.stModel.astSeg[0].astSrcNode[0].unShape.stWhc.u32Height;

    return s32Ret;
}

HI_S32 UnloadModel()
{
    HI_S32 s32Ret;

    SAMPLE_SVP_TRACE_INFO("Enhance Unload model!\n");
    s32Ret = SAMPLE_COMM_SVP_NNIE_UnloadModel(&g_model);
    SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, SAMPLE_COMM_SVP_NNIE_UnloadModel failed with %#x!\n", s32Ret);
    if(HI_SUCCESS == s32Ret)
        g_modelLoad = HI_FALSE;

    return s32Ret;
}

HI_S32 PrintModelInfo()
{
    if(HI_TRUE == g_modelLoad){
        printf("==================>> Model Info:\nTmpBufSize: %d\nNetSegNum: %d\n", 
            g_model.stModel.u32TmpBufSize, 
            g_model.stModel.u32NetSegNum);
        printf("SrcNum: %d\tDstNum: %d\nSrcNodeName: %s\nDstNodeName: %s\nSrcNodeType: %d\tDstNodeType: %d\nSrcNodeChn: %d\tDstNodeChn: %d\nSrcNodeHeight: %d\tDstNodeHeight: %d\nSrcNodeWidth: %d\tDstNodeWidth: %d\n==================>>\n",
            g_model.stModel.astSeg[0].u16SrcNum,
            g_model.stModel.astSeg[0].u16DstNum,
            g_model.stModel.astSeg[0].astSrcNode[0].szName,
            g_model.stModel.astSeg[0].astDstNode[0].szName,
            g_model.stModel.astSeg[0].astSrcNode[0].enType,
            g_model.stModel.astSeg[0].astDstNode[0].enType,
            g_model.stModel.astSeg[0].astSrcNode[0].unShape.stWhc.u32Chn,
            g_model.stModel.astSeg[0].astDstNode[0].unShape.stWhc.u32Chn,
            g_model.stModel.astSeg[0].astSrcNode[0].unShape.stWhc.u32Height,
            g_model.stModel.astSeg[0].astDstNode[0].unShape.stWhc.u32Height,
            g_model.stModel.astSeg[0].astSrcNode[0].unShape.stWhc.u32Width,
            g_model.stModel.astSeg[0].astDstNode[0].unShape.stWhc.u32Width
        );
        return HI_SUCCESS;
    }else{
        printf("Print ModelInfo failed! Model has not been loaded!\n");
        return HI_FAILURE;
    }
}

HI_S32 InitNNIE()
{
    HI_S32 s32Ret;

    /*
     * 设置配置
     * Set configuration
     */
    g_cfg.pszPic = NULL;
    g_cfg.u32MaxInputNum = 1; // max input image num in each batch
    g_cfg.u32MaxRoiNum = 0;
    g_cfg.aenNnieCoreId[0] = SVP_NNIE_ID_0; // set NNIE core
    
    SAMPLE_SVP_TRACE_INFO("Enhance NNIE parameter initialization!\n");
    g_param.pstModel = &g_model.stModel;

    /*
     * 初始化参数
     * Init param
     */
    s32Ret = SAMPLE_COMM_SVP_NNIE_ParamInit(&g_cfg, &g_param);
    SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, SAMPLE_COMM_SVP_NNIE_ParamInit failed with %#x!\n", s32Ret);
    s32Ret = HI_MPI_SVP_NNIE_AddTskBuf(&(g_param.stTaskBuf));
    SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, HI_MPI_SVP_NNIE_AddTskBuf failed with %#x!\n", s32Ret);
        
    return s32Ret;
}

HI_S32 DeinitNNIE()
{
    HI_S32 s32Ret;
    
    s32Ret = HI_MPI_SVP_NNIE_RemoveTskBuf(&(g_param.stTaskBuf));
    SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, HI_MPI_SVP_NNIE_RemoveTskBuf failed with %#x!\n", s32Ret);
    /*
     * 去初始化参数
     * Deinit param
     */
    SAMPLE_SVP_TRACE_INFO("Enhance NNIE parameter deinitialization!\n");
    s32Ret = SAMPLE_COMM_SVP_NNIE_ParamDeinit(&g_param);
    SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_COMM_SVP_NNIE_ParamDeinit failed with %#x!\n", s32Ret);

    return s32Ret;
}

HI_S32 PrintNNIEInfo()
{
    if(HI_TRUE == g_nnieInitFlag){
        printf("==================>> NNIE Info:\nTotalSize: %d\n==================>>\n", 
            g_param.u32TotalSize);
        return HI_SUCCESS;
    }else{
        printf("Print NNIEInfo failed! NNIE has not been initialized!\n");
        return HI_FAILURE;
    }
}

HI_S32 InitAIResultStorage()
{
    HI_S32 s32Ret;
    
    SAMPLE_SVP_TRACE_INFO("Enhance Init AIResultStorage!\n");
    s32Ret = IveImgCreate(&g_aiResult.yuvResult, IVE_IMAGE_TYPE_YUV420SP,
        g_param.astSegData[0].astDst[0].unShape.stWhc.u32Width,
        g_param.astSegData[0].astDst[0].unShape.stWhc.u32Height
    );
    SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, IveImgCreate YUV failed with %#x!\n", s32Ret);
    s32Ret = IveImgCreate(&g_aiResult.rgbResult, IVE_IMAGE_TYPE_U8C3_PLANAR,
        g_param.astSegData[0].astDst[0].unShape.stWhc.u32Width,
        g_param.astSegData[0].astDst[0].unShape.stWhc.u32Height
    );
    SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, IveImgCreate RGB failed with %#x!\n", s32Ret);
    s32Ret = HI_MPI_SYS_MmzAlloc_Cached(&g_aiResult.u64PUSPhyAddr, &g_aiResult.pvPUSVirAddr, "PUS_RESULT", NULL, 3 * g_modelInOutHeight * g_modelInOutWidth);
    SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, MmzAlloc_Cached PUS_RESULT failed with %#x!\n", s32Ret);

    return s32Ret;
}

HI_S32 DeinitAIResultStorage()
{
    SAMPLE_SVP_TRACE_INFO("Enhance Deinit AIResultStorage!\n");
    HI_MPI_SYS_MmzFree(g_aiResult.u64PUSPhyAddr, g_aiResult.pvPUSVirAddr);
    g_aiResult.u64PUSPhyAddr = 0;
    g_aiResult.pvPUSVirAddr = 0;
    IveImgDestroy(&g_aiResult.rgbResult);
    IveImgDestroy(&g_aiResult.yuvResult);
    return HI_SUCCESS;  // 看着不太优雅
}

HI_S32 FillNNIEByImg(const IVE_IMAGE_S *pImg, uint8_t u8NumImg)
{
    for(int i = 0; i < u8NumImg; i++){
        g_param.astSegData[0].astSrc[i].u64PhyAddr = pImg[i].au64PhyAddr[0];
        g_param.astSegData[0].astSrc[i].u64VirAddr = pImg[i].au64VirAddr[0];
    }

    return HI_SUCCESS;
}

// 用循环展开优化，要求输入图像的宽为32的倍数
HI_S32 FetchImgResult(HI_BOOL withPUS)
{
	HI_S32 s32Ret;
    SVP_BLOB_S* pstResBlob = &(g_param.astSegData[0].astDst[0]);
	int Height = pstResBlob->unShape.stWhc.u32Height;
	int Width = pstResBlob->unShape.stWhc.u32Width;
    int Chn = pstResBlob->unShape.stWhc.u32Chn;
    uint32_t stride = g_aiResult.rgbResult.au32Stride[0];
    uint32_t ResStride = pstResBlob->u32Stride;

    int32_t* pNNIEResVirAddr = (int32_t *)(g_param.pvVirAddr);
	uint8_t* pImgVirAddr = HI_TRUE == withPUS ? (uint8_t*)g_aiResult.pvPUSVirAddr : (uint8_t*)g_aiResult.rgbResult.au64VirAddr[0];
	for (uint16_t i = 0; i < Chn * Height; i++)
	{
		for(uint16_t j = 0;j < Width / 32;j++)
		{ 
            // 使用内联汇编实现
            __asm__ volatile (
                "vld1.u32 {q0, q1}, [%[src]]! \n\t"
                "vld1.u32 {q2, q3}, [%[src]]! \n\t"
                "vld1.u32 {q4, q5}, [%[src]]! \n\t"
                "vld1.u32 {q6, q7}, [%[src]]! \n\t"
                "vshrn.u32 d0, q0, #4        \n\t"
                "vshrn.u32 d1, q1, #4        \n\t"
                "vshrn.u32 d2, q2, #4        \n\t"
                "vshrn.u32 d3, q3, #4        \n\t"
                "vshrn.u32 d4, q4, #4        \n\t"
                "vshrn.u32 d5, q5, #4        \n\t"
                "vshrn.u32 d6, q6, #4        \n\t"
                "vshrn.u32 d7, q7, #4        \n\t"
                // 直接使用 q0 包含 d0+d1 的特性
                "vmovn.u16 d0, q0        \n\t"
                "vmovn.u16 d1, q1        \n\t"
                "vmovn.u16 d2, q2        \n\t"
                "vmovn.u16 d3, q3        \n\t"
                "vst1.u8 d0, [%[dst]]!         \n\t"
                "vst1.u8 d1, [%[dst]]!         \n\t"
                "vst1.u8 d2, [%[dst]]!         \n\t"
                "vst1.u8 d3, [%[dst]]!         \n\t"
                : // 无输出操作数（结果通过内存存储）
                : [src] "r" (pNNIEResVirAddr),
                  [dst] "r" (pImgVirAddr)
                : "memory", "q0", "q1", "q2", "q3", "q4", "q5", "q6", "q7", "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7"
            );
            pNNIEResVirAddr += 32;
            pImgVirAddr += 32;
		}
		// pImgVirAddr += stride - Width;
		// pNNIEResVirAddr += ResStride / 4 - Width;
	}
    if(withPUS == HI_TRUE)
        PixelUnshuffle((uint8_t*)g_aiResult.pvPUSVirAddr, (uint8_t*)g_aiResult.rgbResult.au64VirAddr[0]);
    
    s32Ret = ImgRgbToYuv(&g_aiResult.rgbResult, &g_aiResult.yuvResult);
    SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, ImgRgbToYuv failed with %#x!\n", s32Ret);

	return s32Ret;
}

HI_S32 NNIEForward(HI_BOOL bInstant)
{
    HI_S32 s32Ret;
    HI_BOOL bFinish;
    SVP_NNIE_HANDLE hSvpNnieHandle;
    struct timeval start, end;
    long seconds, useconds;
    double mtime;
    
    gettimeofday(&start, NULL);
    /*
     * 网络预测
     * network prediction
     */
    s32Ret = HI_MPI_SVP_NNIE_Forward(&hSvpNnieHandle,
        g_param.astSegData[0].astSrc,
        g_param.pstModel, g_param.astSegData[0].astDst,
        &g_param.astForwardCtrl[0], bInstant);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, HI_MPI_SVP_NNIE_Forward failed!\n");

    if (bInstant) {
        /*
         * 查询任务是否完成
         * Query whether the task is completed
         */
        while (HI_ERR_SVP_NNIE_QUERY_TIMEOUT == (s32Ret =
            HI_MPI_SVP_NNIE_Query(g_param.astForwardCtrl[0].enNnieId,
            hSvpNnieHandle, &bFinish, HI_TRUE))) {
            usleep(USLEEP_TIME);
            SAMPLE_SVP_TRACE(SAMPLE_SVP_ERR_LEVEL_INFO,
                "HI_MPI_SVP_NNIE_Query Query timeout!\n");
        }
    }

    g_bIsInferenceFinished = HI_TRUE;
    
    gettimeofday(&end, NULL);
    seconds  = end.tv_sec  - start.tv_sec;  // 秒差
    useconds = end.tv_usec - start.tv_usec; // 微秒差
    mtime = ((seconds) * 1000 + useconds / 1000.0) + 0.5; // 转换为毫秒
    printf("Forward Elapsed time: %f ms\n", mtime);

    return s32Ret;
}

HI_S32 ComputeOnImg(const IVE_IMAGE_S *pImg, uint8_t u8NumImg)
{
    HI_S32 s32Ret;

    s32Ret = FillNNIEByImg(pImg, u8NumImg);
    s32Ret = NNIEForward(HI_TRUE);
    SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, NNIEForward failed with %#x!\n", s32Ret);

    return s32Ret;
}

// 尽可能优化，对输入图像尺寸有要求：宽必须为16的倍数
HI_S32 PixelUnshuffle(uint8_t* pImg, uint8_t* pResult)
{
    HI_S32 s32Ret = HI_SUCCESS;

    uint32_t hstep = g_modelInOutHeight / 2;
    uint32_t wstep = g_modelInOutWidth / 2;
    uint32_t plane_size = g_modelInOutHeight * g_modelInOutWidth;
    int x, y, hs, c;
    uint32_t src_y_start = 0, dst_y_start = 0;
    uint8_t *channel_src = pImg, *channel_dst = pResult, *src_row1, *src_row2, *dst_row; // 用 , 连续声明指针变量时，每个变量都要带上 * ！否则不带 * 的变量都会变成默认int型

    for (c = 0; c < 3; ++c) {
        src_y_start = 0;
        for (hs = 0; hs < 2; ++hs) {
            src_row1 = channel_src + src_y_start * g_modelInOutWidth;
            src_row2 = channel_src + src_y_start * g_modelInOutWidth + wstep;
            dst_row = channel_dst + hs * g_modelInOutWidth;
            for (y = 0; y < hstep; ++y) {
                for (x = 0; x + 15 < wstep; x += 16) {
                    __asm__ volatile (
                        // 从两个源块各加载16个像素
                        "vld1.8 {d0}, [%[src1]]! \n\t"  // 左半部分
                        "vld1.8 {d1}, [%[src2]]! \n\t"  // 右半部分
                        "vld1.8 {d2}, [%[src1]]! \n\t"
                        "vld1.8 {d3}, [%[src2]]! \n\t"
                        
                        // 交叉存储到目标（块0和块1交替）
                        "vst2.8 {d0, d1}, [%[dst]]! \n\t"
                        "vst2.8 {d2, d3}, [%[dst]]! \n\t"
                        
                        : 
                        : [src1] "r" (src_row1),
                          [src2] "r" (src_row2),
                          [dst] "r" (dst_row)                        
                        : "memory", "d0", "d1", "d2", "d3"
                    );
                    src_row1 += 16; // 汇编指令用的是寄存器，所以内存操作要单独搞
                    src_row2 += 16;
                    dst_row += 32;
                }

                src_row1 += wstep;
                src_row2 += wstep;
                dst_row += g_modelInOutWidth;
            }

            src_y_start += hstep;
        }

        channel_src += plane_size;
        channel_dst += plane_size;
    }

    return s32Ret;
}

#ifdef __cplusplus
}
#endif
