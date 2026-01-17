#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>

// HiSilicon平台相关
#include "hi_comm_video.h"
#include "sample_comm.h"
#include "sdk.h"

// 视频处理相关
#include "../Taurus/smp/sample_media_ai.h"

// 集成程序头文件
#include "integrated_face_mqtt_demo.h"

// 全局控制变量
static int g_video_running = 1;
static pthread_t g_video_thread;
static pthread_t g_mqtt_thread;

// 外部函数声明（来自integrated_face_mqtt_demo.c）
extern uintptr_t face_detection_handle;
extern int running;
extern void face_detection_callback(VIDEO_FRAME_INFO_S* frame);
extern void* mqtt_sender_thread(void* arg);

// 视频处理配置
typedef struct {
    ViCfg viCfg;
    VpssCfg vpssCfg;
    VoCfg voCfg;
    VbCfg vbCfg;
    MppSess *viSess;
    int vpssFd;
    SIZE_S stSize;
    PIC_SIZE_E enPicSize;
    HI_U32 u32BlkSize;
} VideoProcessConfig;

static VideoProcessConfig g_video_config;

// 信号处理函数
void adapter_signal_handler(int sig) {
    printf("\n视频适配器收到信号 %d，正在退出...\n", sig);
    g_video_running = 0;
    running = 0; // 同时设置主程序退出标志
}

// 参考sample_media_ai.c的VI参数配置
static HI_VOID AdapterViPramCfg(ViCfg* viCfg) {
    ViCfgInit(viCfg);
    ViCfgSetDev(viCfg, 0, -1);
    ViCfgSetPipe(viCfg, 0, -1, -1, -1);
    viCfg->astViInfo[0].stPipeInfo.enMastPipeMode = 0;
    ViCfgSetChn(viCfg, 0, -1, -1, -1);
    viCfg->astViInfo[0].stChnInfo.enCompressMode = 1;
}

// 参考sample_media_ai.c的VPSS参数配置
static HI_VOID AdapterVpssParamCfg(VpssCfg* vpssCfg, HI_U32 width, HI_U32 height) {
    VpssCfgInit(vpssCfg);
    VpssCfgSetGrp(vpssCfg, AIC_VPSS_GRP, NULL, width, height);
    vpssCfg->grpAttr.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    VpssCfgAddChn(vpssCfg, AIC_VPSS_ZOUT_CHN, NULL, AICSTART_VI_OUTWIDTH, AICSTART_VI_OUTHEIGHT);
}

// 参考sample_media_ai.c的VB参数配置
static HI_S32 AdapterVbParamCfg(VbCfg* vbCfg, SIZE_S stSize) {
    memset(vbCfg, 0, sizeof(VB_CONFIG_S));
    vbCfg->u32MaxPoolCnt = 2;

    // 获取一帧图片的buffer大小
    HI_U32 u32BlkSize = COMMON_GetPicBufferSize(stSize.u32Width, stSize.u32Height,
        SAMPLE_PIXEL_FORMAT, DATA_BITWIDTH_8, COMPRESS_MODE_SEG, DEFAULT_ALIGN);
    vbCfg->astCommPool[0].u64BlkSize = u32BlkSize;
    vbCfg->astCommPool[0].u32BlkCnt = 10;

    // 获取raw buffer的大小
    u32BlkSize = VI_GetRawBufferSize(stSize.u32Width, stSize.u32Height,
        PIXEL_FORMAT_RGB_BAYER_16BPP, COMPRESS_MODE_NONE, DEFAULT_ALIGN);
    vbCfg->astCommPool[1].u64BlkSize = u32BlkSize;
    vbCfg->astCommPool[1].u32BlkCnt = 4;
    
    return HI_SUCCESS;
}

// 初始化视频处理配置 (参考sample_media_ai.c)
static HI_S32 InitVideoConfig(VideoProcessConfig* config) {
    HI_S32 ret;
    
    // 配置VI参数
    AdapterViPramCfg(&config->viCfg);
    
    // 通过Sensor型号获取enPicSize
    ret = SAMPLE_COMM_VI_GetSizeBySensor(config->viCfg.astViInfo[0].stSnsInfo.enSnsType, &config->enPicSize);
    if (ret != HI_SUCCESS) {
        printf("get pic size by sensor fail, ret=%#x\n", ret);
        return ret;
    }
    
    // 根据enPicSize，得到图片的宽高
    ret = SAMPLE_COMM_SYS_GetPicSize(config->enPicSize, &config->stSize);
    if (ret != HI_SUCCESS) {
        printf("get picture size failed, ret=%#x\n", ret);
        return ret;
    }
    
    printf("Adapter: snsMaxSize=%ux%u\n", config->stSize.u32Width, config->stSize.u32Height);
    
    // 配置VB参数
    ret = AdapterVbParamCfg(&config->vbCfg, config->stSize);
    if (ret != HI_SUCCESS) {
        printf("config VB failed, ret=%#x\n", ret);
        return ret;
    }
    
    // 配置VPSS参数
    AdapterVpssParamCfg(&config->vpssCfg, config->stSize.u32Width, config->stSize.u32Height);
    
    return HI_SUCCESS;
}

// 启动视频处理流程
static HI_S32 StartVideoProcess(VideoProcessConfig* config) {
    HI_S32 ret;
    
    // 创建VI+VPSS会话
    ret = ViVpssCreate(&config->viSess, &config->viCfg, &config->vpssCfg);
    if (ret != HI_SUCCESS) {
        printf("创建VI+VPSS会话失败: %#x\n", ret);
        return ret;
    }
    
    printf("视频处理流程启动成功\n");
    return HI_SUCCESS;
}

// 停止视频处理流程
static HI_S32 StopVideoProcess(VideoProcessConfig* config) {
    if (config->viSess) {
        // 停止VPSS
        VpssStop(&config->vpssCfg);
        
        // 停止VI
        ViStop(&config->viCfg);
        
        // 清理会话
        free(config->viSess);
        config->viSess = NULL;
    }
    
    printf("视频处理流程已停止\n");
    return HI_SUCCESS;
}

// 人脸检测AI处理函数（集成到视频流程中）
static HI_VOID FaceDetectionAiProcess(VIDEO_FRAME_INFO_S* srcFrame, VIDEO_FRAME_INFO_S* dstFrame) {
    if (!srcFrame) {
        return;
    }
    
    // 调用人脸检测回调
    face_detection_callback(srcFrame);
    
    // 如果需要在输出帧上绘制检测结果，可以在这里添加代码
    // 例如：绘制人脸框、注意力状态等
    
    // 简单复制源帧到目标帧（如果需要显示）
    if (dstFrame && srcFrame->stVFrame.u64VirAddr[0] && dstFrame->stVFrame.u64VirAddr[0]) {
        HI_U32 frameSize = srcFrame->stVFrame.u32Stride[0] * srcFrame->stVFrame.u32Height * 3 / 2;
        memcpy((void*)dstFrame->stVFrame.u64VirAddr[0], 
               (void*)srcFrame->stVFrame.u64VirAddr[0], 
               frameSize);
    }
}

// 视频处理主线程
static void* VideoProcessThread(void* arg) {
    (void)arg; // 避免未使用参数警告
    VIDEO_FRAME_INFO_S srcFrame, dstFrame;
    HI_S32 ret;
    
    printf("视频处理线程启动\n");
    
    while (g_video_running) {
        // 从VPSS获取处理后的帧
        ret = HI_MPI_VPSS_GetChnFrame(AIC_VPSS_GRP, AIC_VPSS_ZOUT_CHN, &srcFrame, 1000);
        if (ret != HI_SUCCESS) {
            if (ret != HI_ERR_VPSS_BUF_EMPTY) {
                printf("获取VPSS帧失败: %#x\n", ret);
            }
            usleep(10000); // 10ms
            continue;
        }
        
        // 执行人脸检测AI处理
        FaceDetectionAiProcess(&srcFrame, &dstFrame);
        
        // 释放帧
        HI_MPI_VPSS_ReleaseChnFrame(AIC_VPSS_GRP, AIC_VPSS_ZOUT_CHN, &srcFrame);
        
        // 控制帧率
        usleep(33000); // 约30fps
    }
    
    printf("视频处理线程退出\n");
    return NULL;
}

// 初始化集成系统 (参考sample_media_ai.c的流程)
HI_S32 VideoFaceMqttAdapter_Init(void) {
    HI_S32 ret;
    
    printf("初始化视频人脸MQTT适配器...\n");
    
    // 设置信号处理
    signal(SIGINT, adapter_signal_handler);
    signal(SIGTERM, adapter_signal_handler);
    
    // 初始化视频配置
    ret = InitVideoConfig(&g_video_config);
    if (ret != HI_SUCCESS) {
        printf("初始化视频配置失败: %#x\n", ret);
        return ret;
    }
    
    // 视频缓存池初始化以及MPI系统初始化 (参考sample_media_ai.c)
    ret = SAMPLE_COMM_SYS_Init(&g_video_config.vbCfg);
    if (ret != HI_SUCCESS) {
        printf("system init failed, ret=%#x\n", ret);
        return ret;
    }
    
    // 启动视频处理流程
    ret = StartVideoProcess(&g_video_config);
    if (ret != HI_SUCCESS) {
        printf("启动视频处理失败: %#x\n", ret);
        SAMPLE_COMM_SYS_Exit();
        return ret;
    }
    
    printf("视频人脸MQTT适配器初始化完成\n");
    return HI_SUCCESS;
}

// 启动集成系统
HI_S32 VideoFaceMqttAdapter_Start(void) {
    HI_S32 ret;
    
    printf("启动视频人脸MQTT适配器...\n");
    
    // 启动视频处理线程
    ret = pthread_create(&g_video_thread, NULL, VideoProcessThread, &g_video_config);
    if (ret != 0) {
        printf("创建视频处理线程失败: %d\n", ret);
        return HI_FAILURE;
    }
    
    // 启动MQTT发送线程
    ret = pthread_create(&g_mqtt_thread, NULL, mqtt_sender_thread, NULL);
    if (ret != 0) {
        printf("创建MQTT发送线程失败: %d\n", ret);
        g_video_running = 0;
        pthread_join(g_video_thread, NULL);
        return HI_FAILURE;
    }
    
    printf("视频人脸MQTT适配器启动完成\n");
    return HI_SUCCESS;
}

// 等待系统运行
HI_S32 VideoFaceMqttAdapter_WaitForExit(void) {
    printf("系统运行中，按Ctrl+C退出...\n");
    
    // 等待线程结束
    pthread_join(g_video_thread, NULL);
    pthread_join(g_mqtt_thread, NULL);
    
    return HI_SUCCESS;
}

// 清理集成系统 (参考sample_media_ai.c的清理流程)
HI_S32 VideoFaceMqttAdapter_Cleanup(void) {
    printf("清理视频人脸MQTT适配器...\n");
    
    // 设置退出标志
    g_video_running = 0;
    running = 0;
    
    // 等待线程结束
    if (g_video_thread) {
        pthread_join(g_video_thread, NULL);
        g_video_thread = 0;
    }
    if (g_mqtt_thread) {
        pthread_join(g_mqtt_thread, NULL);
        g_mqtt_thread = 0;
    }
    
    // 停止视频处理
    StopVideoProcess(&g_video_config);
    
    // 解绑VI和VPSS
    if (g_video_config.viSess) {
        SAMPLE_COMM_VI_UnBind_VPSS(g_video_config.viCfg.astViInfo[0].stPipeInfo.aPipe[0],
            g_video_config.viCfg.astViInfo[0].stChnInfo.ViChn, AIC_VPSS_GRP);
    }
    
    // 清理系统资源 (参考sample_media_ai.c)
    SAMPLE_COMM_SYS_Exit();
    
    printf("视频人脸MQTT适配器清理完成\n");
    return HI_SUCCESS;
} 