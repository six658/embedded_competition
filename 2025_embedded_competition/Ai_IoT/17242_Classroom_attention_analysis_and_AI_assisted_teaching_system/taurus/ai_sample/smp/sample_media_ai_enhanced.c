/*
 * Copyright (c) 2024 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * 增强版人脸检测主文件 - 集成实时显示功能
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/prctl.h>
#include <math.h>

#include "sample_comm.h"
#include "sample_media_ai.h"
#include "face_detection_impl.h"
#include "face_display_enhanced.h"
#include "face_detection_api.h"
#include "face_detection_types.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

extern AicMediaInfo g_aicMediaInfo; // 声明为外部变量

/* ========== 全局变量 ========== */
static HI_BOOL g_bAiProcessStopSignal = HI_FALSE;
static pthread_t g_aiProcessThread = 0;
static uintptr_t g_faceDetectModel = 0;
static FaceDisplayContext g_displayContext = {0};

static char acThreadName[16] = {0};

/* ========== 信号处理 ========== */
static void SignalHandler(int signo)
{
    if (SIGINT == signo || SIGTERM == signo) {
        g_bAiProcessStopSignal = HI_TRUE;
        printf("\n收到退出信号，正在清理资源...\n");
    }
}

static void RegisterSignalHandlers(void)
{
    signal(SIGINT, SignalHandler);
    signal(SIGTERM, SignalHandler);
    printf("Signal handlers registered\n");
}

/* ========== 配置函数 ========== */

/**
 * 暂停函数
 * Pause function
 */
static HI_VOID Pause(HI_VOID)
{
    printf("---------------press Enter key to exit!---------------\n");
    (void)getchar();
}

/*
 * VB参数配置
 * VB parameter configuration
 */
static HI_VOID StVbParamCfg(VbCfg *self)
{
    memset_s(&g_aicMediaInfo.vbCfg, sizeof(VB_CONFIG_S), 0, sizeof(VB_CONFIG_S));
    self->u32MaxPoolCnt = 2;  // 减少到2个Pool以降低内存使用

    // VB缓冲池配置：使用实际传感器分辨率
    HI_U32 sensorWidth = g_aicMediaInfo.stSize.u32Width;   // 传感器实际宽度
    HI_U32 sensorHeight = g_aicMediaInfo.stSize.u32Height; // 传感器实际高度
    
    SAMPLE_PRT("VB配置：支持传感器分辨率 %ux%u + 后续VPSS/VO缩放到720P\n", sensorWidth, sensorHeight);

    // Pool0: 传感器主缓冲池 - 支持实际传感器分辨率，使用压缩模式节省内存
    HI_U32 u32YuvBlkSize = COMMON_GetPicBufferSize(sensorWidth, sensorHeight,
        PIXEL_FORMAT_YVU_SEMIPLANAR_420, DATA_BITWIDTH_8, COMPRESS_MODE_SEG, DEFAULT_ALIGN);
    self->astCommPool[0].u64BlkSize = u32YuvBlkSize;
    self->astCommPool[0].u32BlkCnt = 10;  // 与helloworld保持一致

    // Pool1: Raw缓冲池 - 用于RAW数据
    HI_U32 u32RawBlkSize = VI_GetRawBufferSize(sensorWidth, sensorHeight,
        PIXEL_FORMAT_RGB_BAYER_16BPP, COMPRESS_MODE_NONE, DEFAULT_ALIGN);
    self->astCommPool[1].u64BlkSize = u32RawBlkSize;
    self->astCommPool[1].u32BlkCnt = 4;

    SAMPLE_PRT("VB池配置: MaxPoolCnt=%u, Pool0=%u块×%u字节(YUV压缩), Pool1=%u块×%u字节(RAW)\n", 
               self->u32MaxPoolCnt, 
               self->astCommPool[0].u32BlkCnt, (HI_U32)self->astCommPool[0].u64BlkSize,
               self->astCommPool[1].u32BlkCnt, (HI_U32)self->astCommPool[1].u64BlkSize);
}

/*
 * VO参数配置 - 使用Hi3516DV300实际支持的时序
 * VO parameter configuration - Using timing actually supported by Hi3516DV300
 */
static HI_VOID StVoParamCfg(VoCfg *self)
{
    // 获取默认配置
    SAMPLE_COMM_VO_GetDefConfig(self);
    
    // 使用SAMPLE_COMM_VO_GetWH支持的时序
    self->enDstDynamicRange = DYNAMIC_RANGE_SDR8;
    
    // 使用MIPI接口，与helloworld示例保持一致
    self->enVoIntfType = VO_INTF_MIPI;  // 使用MIPI接口
    self->enIntfSync = VO_OUTPUT_USER;  // 使用用户自定义时序，与helloworld一致
    
    // 根据具体的LCD尺寸设置，这里先用默认值
    self->enPicSize = g_aicMediaInfo.enPicSize;

}

/*
 * VPSS参数配置
 * VPSS parameter configuration
 */
static HI_VOID VpssParamCfg(HI_VOID)
{
    VpssCfgInit(&g_aicMediaInfo.vpssCfg);
    
    // VPSS输入：接收传感器实际分辨率
    HI_U32 sensorWidth = g_aicMediaInfo.stSize.u32Width;   // 传感器实际宽度
    HI_U32 sensorHeight = g_aicMediaInfo.stSize.u32Height; // 传感器实际高度
    
    VpssCfgSetGrp(&g_aicMediaInfo.vpssCfg, AIC_VPSS_GRP, NULL, sensorWidth, sensorWidth);
    g_aicMediaInfo.vpssCfg.grpAttr.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    
    // 添加通道1（缩放通道，用于AI处理）- 改为480x800以匹配VO显示
    VpssCfgAddChn(&g_aicMediaInfo.vpssCfg, AIC_VPSS_ZOUT_CHN, NULL, 480, 800);
    
    HI_ASSERT(!g_aicMediaInfo.viSess);
}

/* ========== 增强的人脸检测处理函数 ========== */
static HI_VOID FaceDetectionEnhancedAiProcess(VIDEO_FRAME_INFO_S frm, VO_LAYER voLayer, VO_CHN voChn)
{
    HI_S32 ret;
    
    // 使用增强的显示功能进行人脸检测和显示
    ret = FaceDetectionProcessWithDisplay(&frm, g_faceDetectModel, &g_displayContext, voLayer, voChn);
    if (ret != HI_SUCCESS) {
        printf("[ENHANCED_FACE_DETECTION][ERROR] Enhanced face detection process failed, ret=%#x\n", ret);
        
        // 如果增强处理失败，至少要显示原始帧
        ret = HI_MPI_VO_SendFrame(voLayer, voChn, &frm, 0);
        if (ret != HI_SUCCESS) {
            printf("HI_MPI_VO_SendFrame failed for fallback frame, ret=%#x\n", ret);
        }
    }
}

/* ========== 增强的人脸检测线程 ========== */
static HI_VOID* GetVpssChnFrameFaceDetectionEnhanced(HI_VOID* arg)
{
    int ret;
    VIDEO_FRAME_INFO_S frm;
    HI_S32 s32MilliSec = 1000;
    VO_LAYER voLayer = 0;
    VO_CHN voChn = 0;
    static HI_U32 frameCount = 0;
    static HI_U32 statsFrameCount = 0;

    printf("[ENHANCED_FACE_DETECTION] Starting enhanced face detection thread\n");

    while (HI_FALSE == g_bAiProcessStopSignal) {
        ret = HI_MPI_VPSS_GetChnFrame(g_aicMediaInfo.vpssGrp, g_aicMediaInfo.vpssChn0, &frm, s32MilliSec);
        if (ret != 0) {
            if (ret == HI_ERR_VPSS_BUF_EMPTY) {
                usleep(5000); // 5ms
            } else {
                usleep(10000); // 10ms for other errors
            }
            continue;
        }
        
        frameCount++;
        
        // 根据配置决定处理频率（可以降低CPU负载）
        if (frameCount % DETECTION_FRAME_SKIP == 0) {
            FaceDetectionEnhancedAiProcess(frm, voLayer, voChn);
        } else {
            // 跳过的帧直接显示
            ret = HI_MPI_VO_SendFrame(voLayer, voChn, &frm, 0);
            if (ret != HI_SUCCESS) {
                printf("HI_MPI_VO_SendFrame failed for skipped frame, ret=%#x\n", ret);
            }
        }
        
        // 释放帧
        ret = HI_MPI_VPSS_ReleaseChnFrame(g_aicMediaInfo.vpssGrp, g_aicMediaInfo.vpssChn0, &frm);
        if (ret != HI_SUCCESS) {
            printf("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed,Grp(%d) chn(%d)!\n",
                ret, g_aicMediaInfo.vpssGrp, g_aicMediaInfo.vpssChn0);
        }
        
        // 定期打印统计信息
        statsFrameCount++;
        if (statsFrameCount % (30 * DISPLAY_FRAME_RATE) == 0) { // 每30秒打印一次
            FaceDisplayPrintStats(&g_displayContext);
        }
        
        usleep(33000); // 约30fps，33ms间隔
    }

    printf("[ENHANCED_FACE_DETECTION] Enhanced face detection thread stopped\n");
    return HI_NULL;
}

/* ========== 线程创建函数 ========== */
static HI_S32 FaceDetectionEnhancedAiThreadProcess(HI_VOID)
{
    HI_S32 s32Ret;

    snprintf_s(acThreadName, sizeof(acThreadName), sizeof(acThreadName) - 1, "FaceDetectEnh");
    prctl(PR_SET_NAME, (unsigned long)acThreadName, 0, 0, 0);

    s32Ret = pthread_create(&g_aiProcessThread, 0, GetVpssChnFrameFaceDetectionEnhanced, NULL);

    return s32Ret;
}

/* ========== 模型清理函数 ========== */
static HI_S32 PauseDoUnloadFaceDetectionEnhancedModel(HI_VOID)
{
    printf("[ENHANCED_FACE_DETECTION] Unloading enhanced face detection model...\n");
    
    // 停止显示模块
    FaceDisplayDeinit(&g_displayContext);
    
    // 卸载人脸检测模型
    if (g_faceDetectModel != 0) {
        FaceDetection_Destroy(g_faceDetectModel);
        g_faceDetectModel = 0;
        printf("[ENHANCED_FACE_DETECTION] Enhanced face detection model unloaded successfully\n");
    }
    
    return HI_SUCCESS;
}

/* ========== 主函数 ========== */
HI_S32 SAMPLE_MEDIA_FACE_DETECTION_ENHANCED(HI_VOID)
{
    HI_S32 s32Ret;
    HI_S32 fd = 0;
    FaceDisplayConfig displayConfig;

    printf("Enhanced face detection demo start (with real-time display)...\n");
    
    // 注册信号处理函数
    RegisterSignalHandlers();

    // 检查模型文件是否存在
    if (access(FACE_DETECTION_MODEL_PATH, F_OK) != 0) {
        printf("ERROR: Face detection model file not found: %s\n", FACE_DETECTION_MODEL_PATH);
        return HI_FAILURE;
    }
    printf("✓ Face detection model file found: %s\n", FACE_DETECTION_MODEL_PATH);

    // 初始化人脸检测模型
    FaceDetectionConfig faceConfig;
    FaceDetection_GetDefaultConfig(&faceConfig);
    g_faceDetectModel = FaceDetection_Init(FACE_DETECTION_MODEL_PATH, &faceConfig);
    if (g_faceDetectModel == 0) {
        printf("ERROR: Face detect init failed\n");
        return HI_FAILURE;
    }
    printf("✓ Face detection model initialized successfully\n");

    // 初始化增强显示模块
    FaceDisplayGetDefaultConfig(&displayConfig);
    displayConfig.enableDisplay = HI_TRUE;
    displayConfig.enableStats = HI_TRUE;
    displayConfig.displayType = DRAW_TYPE_RECT_WITH_INFO;
    displayConfig.boxColor = COLOR_GREEN;
    displayConfig.minConfidence = 25.0f; // 降低阈值以检测更多人脸
    
    s32Ret = FaceDisplayInit(&g_displayContext, &displayConfig, AIC_VPSS_GRP, AIC_VPSS_ZOUT_CHN);
    if (s32Ret != HI_SUCCESS) {
        printf("ERROR: Face display init failed, ret=%#x\n", s32Ret);
        FaceDetection_Destroy(g_faceDetectModel);
        return s32Ret;
    }
    printf("✓ Enhanced display module initialized successfully\n");

    // 配置VI参数
    ViPramCfg();

    // 通过Sensor型号获取enPicSize
    s32Ret = SAMPLE_COMM_VI_GetSizeBySensor(g_aicMediaInfo.viCfg.astViInfo[0].stSnsInfo.enSnsType,
        &g_aicMediaInfo.enPicSize);
    if (s32Ret != HI_SUCCESS) {
        printf("ERROR: get picture size by sensor failed, ret=%#x\n", s32Ret);
        FaceDetection_Destroy(g_faceDetectModel);
        return s32Ret;
    }

    // 根据enPicSize，得到图片的宽高
    s32Ret = SAMPLE_COMM_SYS_GetPicSize(g_aicMediaInfo.enPicSize, &g_aicMediaInfo.stSize);
    if (s32Ret != HI_SUCCESS) {
        printf("ERROR: get picture size failed, ret=%#x\n", s32Ret);
        FaceDetection_Destroy(g_faceDetectModel);
        return s32Ret;
    }
    printf("AIC: snsMaxSize=%ux%u\n", g_aicMediaInfo.stSize.u32Width, g_aicMediaInfo.stSize.u32Height);

    // 配置VB参数
    StVbParamCfg(&g_aicMediaInfo.vbCfg);

    // 系统初始化
    s32Ret = SAMPLE_COMM_SYS_Init(&g_aicMediaInfo.vbCfg);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "system init failed, s32Ret=%#x\n", s32Ret);

    printf("\n--- AI Demo VI Config Debug ---\n");
    printf("enSnsType: %d\n", g_aicMediaInfo.viCfg.astViInfo[0].stSnsInfo.enSnsType);
    printf("s32WorkingViNum: %d\n", g_aicMediaInfo.viCfg.s32WorkingViNum);
    printf("as32WorkingViId[0]: %d\n", g_aicMediaInfo.viCfg.as32WorkingViId[0]);
    printf("MipiDev: %d\n", g_aicMediaInfo.viCfg.astViInfo[0].stSnsInfo.MipiDev);
    printf("--- End VI Config Debug ---\n\n");

    // 配置MIPI显示
    s32Ret = SAMPLE_VO_CONFIG_MIPI(&fd); // 重新启用
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT, "CONFIG MIPI FAIL.s32Ret:0x%x\n", s32Ret);

    // 配置VPSS参数
    VpssParamCfg();
    s32Ret = ViVpssCreate(&g_aicMediaInfo.viSess, &g_aicMediaInfo.viCfg, &g_aicMediaInfo.vpssCfg);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT2, "ViVpss Sess create FAIL, ret=%#x\n", s32Ret);
    g_aicMediaInfo.vpssGrp = AIC_VPSS_GRP;
    g_aicMediaInfo.vpssChn0 = AIC_VPSS_ZOUT_CHN;

    // 配置VO参数
    StVoParamCfg(&g_aicMediaInfo.voCfg);

    // 启动VO
    s32Ret = SampleCommVoStartMipi(&g_aicMediaInfo.voCfg);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT2, "start vo FAIL. s32Ret: 0x%x\n", s32Ret);

    // VPSS绑定VO
    s32Ret = SAMPLE_COMM_VPSS_Bind_VO(g_aicMediaInfo.vpssGrp, g_aicMediaInfo.vpssChn0, g_aicMediaInfo.voCfg.VoDev, 0);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT2, "vo bind vpss FAIL. s32Ret: 0x%x\n", s32Ret);

    printf("✓ Video pipeline established: VI->VPSS->VO->MIPI\n");
    printf("✓ Starting enhanced face detection with real-time display...\n");

    // 创建增强的工作线程
    s32Ret = FaceDetectionEnhancedAiThreadProcess();
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "enhanced face detection ai thread create fail:%s\n", strerror(s32Ret));

    printf("===============================================\n");
    printf("Enhanced Face Detection Demo Running...\n");
    printf("Features:\n");
    printf("- Real-time face detection with YOLOv3\n");
    printf("- Live drawing of detection boxes on display\n");
    printf("- Statistical information tracking\n");
    printf("- Optimized performance with frame skipping\n");
    printf("Press Enter key to exit!\n");
    printf("===============================================\n");

    // 等待用户输入退出
    Pause();
    g_bAiProcessStopSignal = HI_TRUE;
    
    // 等待线程结束
    pthread_join(g_aiProcessThread, NULL);
    g_aiProcessThread = 0;
    
    // 打印最终统计信息
    printf("\n========== Final Statistics ==========\n");
    FaceDisplayPrintStats(&g_displayContext);
    
    // 清理资源
    PauseDoUnloadFaceDetectionEnhancedModel();

    // 清理视频管道
    SAMPLE_COMM_VPSS_UnBind_VO(g_aicMediaInfo.vpssGrp, g_aicMediaInfo.vpssChn0, g_aicMediaInfo.voCfg.VoDev, 0);
    SAMPLE_VO_DISABLE_MIPITx(fd); // 重新启用
    SampleCloseMipiTxFd(fd); // 重新启用
    system("echo 0 > /sys/class/gpio/gpio55/value");

EXIT2:
    SAMPLE_COMM_VO_StopVO(&g_aicMediaInfo.voCfg);
EXIT1:
    VpssStop(&g_aicMediaInfo.vpssCfg);
    SAMPLE_COMM_VI_UnBind_VPSS(g_aicMediaInfo.viCfg.astViInfo[0].stPipeInfo.aPipe[0],
        g_aicMediaInfo.viCfg.astViInfo[0].stChnInfo.ViChn, g_aicMediaInfo.vpssGrp);
    ViStop(&g_aicMediaInfo.viCfg);
    free(g_aicMediaInfo.viSess);
EXIT:
    SAMPLE_COMM_SYS_Exit();
    
    printf("Enhanced face detection demo exit\n");
    return s32Ret;
} 