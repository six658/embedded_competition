#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <sys/time.h>
#include <sys/select.h>
#include <errno.h>
#include <math.h>
#include <sys/prctl.h>
#include <limits.h>
#include "sample_comm.h"
#include "hi_mipi_tx.h"
#include "CarUtil.h"
#include "autoconf.h"
#include "../rtsp_lib/rtsp_demo.h"
#include "../rtsp_lib/rtsp_push_client.h"
#include "CarLcd.h"
#include "CarAudio.h"
#include "../mp4_lib/mp4v2.h"
#include "../ai/yolo.h"
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define PER_UNIT        1024
extern rtsp_demo_handle g_rtsplive;
extern rtsp_session_handle session;
extern RTSP_PushClient* g_rtsp_pc; // 全局推流管理
extern rtsp_session_c*  g_rtsp_ss; // 全局推流会话管理
extern HI_BOOL g_bRecordingEnabled;// 是否允许录制
extern HI_BOOL g_bIsRecording;     // 是否正在录制
extern MP4FileHandle g_hMP4File;   // 当前MP4文件句柄
extern MP4TrackId g_videoTrack;    // 当前视频轨道ID
extern int g_fps;                  // 视频帧率统计
static SAMPLE_VENC_GETSTREAM_PARA_S gs_stPara;
static pthread_t gs_VencPid;
static AI_PARA_S gs_aiPara;
static pthread_t g_aiProcessThread = 0;
LcdMediaInfo g_lcdMediaInfo = {0};

HI_S32 VENC_SYS_Init(HI_U32 u32SupplementConfig,SAMPLE_SNS_TYPE_E  enSnsType)
{
    HI_S32 s32Ret;
    HI_U64 u64BlkSize;
    VB_CONFIG_S stVbConf;
    PIC_SIZE_E enSnsSize;
    SIZE_S     stSnsSize;

    memset(&stVbConf, 0, sizeof(VB_CONFIG_S));

    s32Ret = SAMPLE_COMM_VI_GetSizeBySensor(enSnsType, &enSnsSize);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_VI_GetSizeBySensor failed!\n");
        return s32Ret;
    }

    s32Ret = SAMPLE_COMM_SYS_GetPicSize(enSnsSize, &stSnsSize);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_SYS_GetPicSize failed!\n");
        return s32Ret;
    }

    // u64BlkSize = COMMON_GetPicBufferSize(stSnsSize.u32Width, stSnsSize.u32Height, PIXEL_FORMAT_YVU_SEMIPLANAR_422, DATA_BITWIDTH_8, COMPRESS_MODE_SEG,DEFAULT_ALIGN);
    u64BlkSize = COMMON_GetPicBufferSize(stSnsSize.u32Width, stSnsSize.u32Height, PIXEL_FORMAT_YVU_SEMIPLANAR_422, DATA_BITWIDTH_8, COMPRESS_MODE_SEG,DEFAULT_ALIGN);
    stVbConf.astCommPool[0].u64BlkSize   = u64BlkSize;
    stVbConf.astCommPool[0].u32BlkCnt    = 10;

    // u64BlkSize = COMMON_GetPicBufferSize(720, 576, PIXEL_FORMAT_YVU_SEMIPLANAR_422, DATA_BITWIDTH_8, COMPRESS_MODE_SEG,DEFAULT_ALIGN);
    u64BlkSize = COMMON_GetPicBufferSize(1920, 1080, PIXEL_FORMAT_YVU_SEMIPLANAR_420, DATA_BITWIDTH_8, COMPRESS_MODE_SEG,DEFAULT_ALIGN);
    stVbConf.astCommPool[1].u64BlkSize   = u64BlkSize;
    stVbConf.astCommPool[1].u32BlkCnt    = 10;

    // u64BlkSize = COMMON_GetPicBufferSize(1920, 1080, PIXEL_FORMAT_YVU_SEMIPLANAR_420, DATA_BITWIDTH_8, COMPRESS_MODE_SEG,DEFAULT_ALIGN);
    u64BlkSize = VI_GetRawBufferSize(2592, 1536, PIXEL_FORMAT_RGB_BAYER_16BPP, COMPRESS_MODE_NONE,DEFAULT_ALIGN);
    stVbConf.astCommPool[2].u64BlkSize   = u64BlkSize;
    stVbConf.astCommPool[2].u32BlkCnt    = 10;

    stVbConf.u32MaxPoolCnt = 3;

    if(0 == u32SupplementConfig)
    {
        s32Ret = SAMPLE_COMM_SYS_Init(&stVbConf);
    }
    else
    {
        s32Ret = SAMPLE_COMM_SYS_InitWithVbSupplement(&stVbConf,u32SupplementConfig);
    }
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_SYS_GetPicSize failed!\n");
        return s32Ret;
    }

    return HI_SUCCESS;
}

HI_S32 VENC_VI_Init( SAMPLE_VI_CONFIG_S *pstViConfig, HI_BOOL bLowDelay, HI_U32 u32SupplementConfig)
{
    HI_S32              s32Ret;
    SAMPLE_SNS_TYPE_E   enSnsType;
    ISP_CTRL_PARAM_S    stIspCtrlParam;
    HI_U32              u32FrameRate;
    // HI_S32              mipi_fd = 0;//mipi屏幕的文件描述符

    enSnsType = pstViConfig->astViInfo[0].stSnsInfo.enSnsType;

    pstViConfig->as32WorkingViId[0]                           = 0;
    pstViConfig->s32WorkingViNum                              = 1;
    pstViConfig->astViInfo[0].stPipeInfo.aPipe[0]          = 0;
    pstViConfig->astViInfo[0].stChnInfo.ViChn              = 0;
    pstViConfig->astViInfo[0].stChnInfo.enDynamicRange     = DYNAMIC_RANGE_SDR8;
    pstViConfig->astViInfo[0].stChnInfo.enPixFormat        = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    pstViConfig->astViInfo[0].stSnsInfo.MipiDev            = SAMPLE_COMM_VI_GetComboDevBySensor(pstViConfig->astViInfo[0].stSnsInfo.enSnsType, 0);
    pstViConfig->astViInfo[0].stSnsInfo.s32BusId           = 0;

    pstViConfig->astViInfo[0].stDevInfo.ViDev              = 0;
    pstViConfig->astViInfo[0].stDevInfo.enWDRMode          = WDR_MODE_NONE;

    if(HI_TRUE == bLowDelay)
    {
        pstViConfig->astViInfo[0].stPipeInfo.enMastPipeMode     = VI_ONLINE_VPSS_ONLINE;
    }
    else
    {
        pstViConfig->astViInfo[0].stPipeInfo.enMastPipeMode     = VI_OFFLINE_VPSS_OFFLINE;
    }
    s32Ret = VENC_SYS_Init(u32SupplementConfig,enSnsType);
    if(s32Ret != HI_SUCCESS)
    {
        SAMPLE_PRT("Init SYS err for %#x!\n", s32Ret);
        return s32Ret;
    }

    /*设置VO至MIPI通路，获取MIPI设备*/
    s32Ret = SAMPLE_VO_CONFIG_MIPI(&g_lcdMediaInfo.mipi_fd);
    if(s32Ret != HI_SUCCESS)
    {
        SAMPLE_PRT("VO_CONFIG_MIPI err for %#x!\n", s32Ret);
        return s32Ret;
    }
    
    pstViConfig->astViInfo[0].stPipeInfo.aPipe[1]          = -1;
    pstViConfig->astViInfo[0].stPipeInfo.aPipe[2]          = -1;
    pstViConfig->astViInfo[0].stPipeInfo.aPipe[3]          = -1;

    
    
    
    pstViConfig->astViInfo[0].stChnInfo.enVideoFormat      = VIDEO_FORMAT_LINEAR;
    pstViConfig->astViInfo[0].stChnInfo.enCompressMode     = COMPRESS_MODE_SEG;//COMPRESS_MODE_SEG;
    s32Ret = SAMPLE_COMM_VI_SetParam(pstViConfig);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_VI_SetParam failed with %d!\n", s32Ret);
        return s32Ret;
    }

    SAMPLE_COMM_VI_GetFrameRateBySensor(enSnsType, &u32FrameRate);

    s32Ret = HI_MPI_ISP_GetCtrlParam(pstViConfig->astViInfo[0].stPipeInfo.aPipe[0], &stIspCtrlParam);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("HI_MPI_ISP_GetCtrlParam failed with %d!\n", s32Ret);
        return s32Ret;
    }
    stIspCtrlParam.u32StatIntvl  = u32FrameRate/30;

    s32Ret = HI_MPI_ISP_SetCtrlParam(pstViConfig->astViInfo[0].stPipeInfo.aPipe[0], &stIspCtrlParam);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("HI_MPI_ISP_SetCtrlParam failed with %d!\n", s32Ret);
        return s32Ret;
    }

    s32Ret = SAMPLE_COMM_VI_StartVi(pstViConfig);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_COMM_SYS_Exit();
        SAMPLE_PRT("SAMPLE_COMM_VI_StartVi failed with %d!\n", s32Ret);
        return s32Ret;
    }

    return HI_SUCCESS;
}

HI_S32 VENC_VPSS_Init(VPSS_GRP VpssGrp, HI_BOOL* pabChnEnable, DYNAMIC_RANGE_E enDynamicRange,PIXEL_FORMAT_E enPixelFormat,SIZE_S stSize[],SAMPLE_SNS_TYPE_E enSnsType)
{
    HI_S32 i;
    HI_S32 s32Ret;
    PIC_SIZE_E      enSnsSize;
    SIZE_S          stSnsSize;
    VPSS_GRP_ATTR_S stVpssGrpAttr = {0};
    VPSS_CHN_ATTR_S stVpssChnAttr[VPSS_MAX_PHY_CHN_NUM];
    static const uint32_t depthDef = 2;

    s32Ret = SAMPLE_COMM_VI_GetSizeBySensor(enSnsType, &enSnsSize);
    if (HI_SUCCESS != s32Ret)
    {
        EPT("SAMPLE_COMM_VI_GetSizeBySensor failed!\n");
        return s32Ret;
    }

    s32Ret = SAMPLE_COMM_SYS_GetPicSize(enSnsSize, &stSnsSize);
    if (HI_SUCCESS != s32Ret)
    {
        EPT("SAMPLE_COMM_SYS_GetPicSize failed!\n");
        return s32Ret;
    }


    stVpssGrpAttr.enDynamicRange = enDynamicRange;
    stVpssGrpAttr.enPixelFormat  = enPixelFormat;
    stVpssGrpAttr.u32MaxW        = stSnsSize.u32Width;
    stVpssGrpAttr.u32MaxH        = stSnsSize.u32Height;
    stVpssGrpAttr.stFrameRate.s32SrcFrameRate = -1;
    stVpssGrpAttr.stFrameRate.s32DstFrameRate = -1;
    stVpssGrpAttr.bNrEn = HI_TRUE;
    stVpssGrpAttr.stNrAttr.enNrType = VPSS_NR_TYPE_VIDEO;
    stVpssGrpAttr.stNrAttr.enNrMotionMode = NR_MOTION_MODE_NORMAL;
    stVpssGrpAttr.stNrAttr.enCompressMode = COMPRESS_MODE_FRAME;


    for(i=0; i<VPSS_MAX_PHY_CHN_NUM; i++)
    {
        if(HI_TRUE == pabChnEnable[i])
        {
            stVpssChnAttr[i].u32Width                     = stSize[i].u32Width;
            stVpssChnAttr[i].u32Height                    = stSize[i].u32Height;
            stVpssChnAttr[i].enChnMode                    = VPSS_CHN_MODE_USER;
            stVpssChnAttr[i].enCompressMode               = COMPRESS_MODE_NONE;//COMPRESS_MODE_SEG;
            stVpssChnAttr[i].enDynamicRange               = enDynamicRange;
            stVpssChnAttr[i].enPixelFormat                = enPixelFormat;
            stVpssChnAttr[i].stFrameRate.s32SrcFrameRate  = -1;
            stVpssChnAttr[i].stFrameRate.s32DstFrameRate  = -1;
            // stVpssChnAttr[i].u32Depth                     = 0;
            stVpssChnAttr[i].u32Depth                     = depthDef;
            stVpssChnAttr[i].bMirror                      = HI_FALSE;
            stVpssChnAttr[i].bFlip                        = HI_FALSE;
            stVpssChnAttr[i].enVideoFormat                = VIDEO_FORMAT_LINEAR;
            stVpssChnAttr[i].stAspectRatio.enMode         = ASPECT_RATIO_NONE;
            SAMPLE_PRT("设置通道[%d]分辨率:Width = %d,Height = %d\n", i,stSize[i].u32Width,stSize[i].u32Height);
        }
    }

    s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, pabChnEnable,&stVpssGrpAttr,stVpssChnAttr);
    if(s32Ret != HI_SUCCESS)
    {
        EPT("start VPSS fail for %#x!\n", s32Ret);
    }

    return s32Ret;
}

HI_S32 COMM_VENC_GetGopAttr(VENC_GOP_MODE_E enGopMode, VENC_GOP_ATTR_S *pstGopAttr)
{
    if (pstGopAttr == NULL) {
        SAMPLE_PRT("null pointer\n");
        return HI_FAILURE;
    }
    switch (enGopMode) {
        case VENC_GOPMODE_NORMALP:
            pstGopAttr->enGopMode = VENC_GOPMODE_NORMALP;
            pstGopAttr->stNormalP.s32IPQpDelta = 2; /* set 2 */
            break;
        case VENC_GOPMODE_SMARTP:
            pstGopAttr->enGopMode = VENC_GOPMODE_SMARTP;
            pstGopAttr->stSmartP.s32BgQpDelta = 4; /* set 4 */
            pstGopAttr->stSmartP.s32ViQpDelta = 2; /* set 2 */
            pstGopAttr->stSmartP.u32BgInterval = 90; /* set 90 */
            break;

        case VENC_GOPMODE_DUALP:
            pstGopAttr->enGopMode = VENC_GOPMODE_DUALP;
            pstGopAttr->stDualP.s32IPQpDelta = 4; /* set 4 */
            pstGopAttr->stDualP.s32SPQpDelta = 2; /* set 2 */
            pstGopAttr->stDualP.u32SPInterval = 3; /* set 3 */
            break;

        case VENC_GOPMODE_BIPREDB:
            pstGopAttr->enGopMode = VENC_GOPMODE_BIPREDB;
            pstGopAttr->stBipredB.s32BQpDelta = -2; /* set -2 */
            pstGopAttr->stBipredB.s32IPQpDelta = 3; /* set 3 */
            pstGopAttr->stBipredB.u32BFrmNum = 2; /* set 2 */
            break;

        default:
            SAMPLE_PRT("not support the gop mode !\n");
            return HI_FAILURE;
            break;
    }
    return HI_SUCCESS;
}

static HI_S32 VENC_GetFilePostfix(PAYLOAD_TYPE_E enPayload, HI_CHAR *szFilePostfix, HI_U8 len)
{
    if (szFilePostfix == NULL) {
        SAMPLE_PRT("null pointer\n");
        return HI_FAILURE;
    }

    if (PT_H264 == enPayload) {
        if (strcpy_s(szFilePostfix, len, ".h264") != EOK) {
            return HI_FAILURE;
        }
    } else if (PT_H265 == enPayload) {
        if (strcpy_s(szFilePostfix, len, ".h265") != EOK) {
            return HI_FAILURE;
        }
    } else if (PT_JPEG == enPayload) {
        if (strcpy_s(szFilePostfix, len, ".jpg") != EOK) {
            return HI_FAILURE;
        }
    } else if (PT_MJPEG == enPayload) {
        if (strcpy_s(szFilePostfix, len, ".mjp") != EOK) {
            return HI_FAILURE;
        }
    } else {
        SAMPLE_PRT("payload type err!\n");
        return HI_FAILURE;
    }
    return HI_SUCCESS;
}

// 在程序初始化时设置时区（例如在main函数中调用）
void InitTimeZone() {
    setenv("TZ", "Asia/Shanghai", 1); // 根据实际时区设置
    tzset();
}

/**
 * @brief 获取当前时间作为文件名（修正版）
 * @param buffer 输出缓冲区
 * @param bufSize 缓冲区大小
 */
void GetTimeFileName(char *buffer, size_t bufSize) {
    if (!buffer || bufSize < 20) {
        return;
    }
    
    time_t rawtime;
    struct tm timeinfo;
    
    // 获取当前时间
    time(&rawtime);
    if (rawtime == -1) {
        perror("Failed to get time");
        return;
    }
    
    // 使用线程安全的localtime_r替代localtime
    if (!localtime_r(&rawtime, &timeinfo)) {
        perror("localtime_r failed");
        return;
    }
    
    // 修改时间格式: YYYY-MM-DD_HH-MM-SS_Car.mp4（更易读）
    strftime(buffer, bufSize, "%Y-%m-%d_%H-%M-%S_CarVideo.mp4", &timeinfo);
}

/**
 * @brief 保存H.264视频流到MP4文件
 * @param stStream 编码后的视频流
 * @return HI_SUCCESS 成功; 其他值 失败
 */
HI_S32 SAVE_VENC_MP4(VENC_STREAM_S *stStream)
{
    static HI_BOOL s_bSPSWritten = HI_FALSE;  // SPS参数集是否已写入
    static HI_BOOL s_bPPSWritten = HI_FALSE;  // PPS参数集是否已写入
    static HI_U32 s_u32SkipFrames = 0;        // 已跳过的帧数
    char szMP4FileName[64] = {0};            // 文件名缓冲区
    char szFilePath[128] = {0};               // 完整文件路径
    int j = 0;
    int len = 0;
    char *pData = NULL;
    char isSyncSample = 0;

    // 检查参数
    if (NULL == stStream) {
        printf("Invalid parameter: stStream is NULL\n");
        return HI_FAILURE;
    }

    // 如果没有开启录制但是g_hMP4File不是NULL,代表上一次没有正确将MP4文件关闭
    if (HI_FALSE == g_bRecordingEnabled && g_hMP4File != NULL) {
        MP4Close(g_hMP4File, 0);
        printf("关闭SD卡中的视频录制MP4文件\n");
        sync();  // 对于FAT文件系统，可以考虑添加sync调用，确保所有缓存写入磁盘
        g_hMP4File = NULL;
        g_videoTrack = 0;
        g_bIsRecording = HI_FALSE;
        return HI_SUCCESS;
    }

    // 如果没有开启录制，直接返回
    if (HI_FALSE == g_bRecordingEnabled) {
        return HI_SUCCESS;
    }

    // 当开始新的录制时，创建新的MP4文件
    if (HI_TRUE == g_bRecordingEnabled && HI_FALSE == g_bIsRecording) {
        // 如果上一个文件未关闭，先关闭它
        if (g_hMP4File != NULL) {
            printf("Closing previous MP4 file\n");
            MP4Close(g_hMP4File, 0);
            g_hMP4File = NULL;
            g_videoTrack = 0;
        }

        // 重置状态
        s_bSPSWritten = HI_FALSE;
        s_bPPSWritten = HI_FALSE;
        s_u32SkipFrames = 0;
        
        // 生成基于当前时间的文件名
        GetTimeFileName(szMP4FileName, sizeof(szMP4FileName));
        // strncpy(szMP4FileName, "video.mp4", sizeof(szMP4FileName) - 1);  // 限制复制的最大长度
        // szMP4FileName[sizeof(szMP4FileName) - 1] = '\0';  // 确保字符串以 null 字符结尾
        
        // 确保存储目录存在
        // mkdir("/SD", 0777);  // 尝试创建目录（如果不存在）
        // // 修改目录创建逻辑
        // if (mkdir("/SD", 0777) != 0 && errno != EEXIST) {
        //     printf("Failed to create /SD directory: %s\n", strerror(errno));
        //     return HI_FAILURE;
        // }
        // 构建完整的文件路径
        snprintf(szFilePath, sizeof(szFilePath), "/SD/%s", szMP4FileName);

        // 确保存储目录存在
        // mkdir("./Videos", 0777);  // 尝试创建目录（如果不存在）
        // // 构建完整的文件路径
        // snprintf(szFilePath, sizeof(szFilePath), "./Videos/%s", szMP4FileName);
        
        // 创建MP4文件
        g_hMP4File = MP4CreateEx(szFilePath, 0, 1, 1, 0, 0, 0, 0);
        if (g_hMP4File == MP4_INVALID_FILE_HANDLE) {
            printf("Failed to create MP4 file: %s\n", szFilePath);
            return HI_FAILURE;
        }
        
        // 设置MP4时间尺度
        MP4SetTimeScale(g_hMP4File, 90000);  // 90kHz
        
        printf("Started recording to file: %s,g_hMP4File = %p\n", szFilePath,g_hMP4File);
        g_bIsRecording = HI_TRUE;
    }

    // 如果正在录制，处理视频帧
    if (HI_TRUE == g_bIsRecording) {
        // 跳过前几帧以等待编码器稳定
        if (s_u32SkipFrames < 10) {
            s_u32SkipFrames++;
            return HI_SUCCESS;
        }

        // 处理每个数据包
        for (j = 0; j < stStream->u32PackCount; j++) {
            len = stStream->pstPack[j].u32Len - stStream->pstPack[j].u32Offset;
            pData = (stStream->pstPack[j].pu8Addr + stStream->pstPack[j].u32Offset);
            
            // 处理SPS数据包
            if (stStream->pstPack[j].DataType.enH264EType == H264E_NALU_SPS) {
                if (HI_FALSE == s_bSPSWritten) {
                    printf("Writing SPS data\n");
                    
                    // 检查数据长度是否足够
                    if (len <= 4) {
                        printf("SPS data too short\n");
                        continue;
                    }
                    
                    // 添加H.264视频轨道
                    g_videoTrack = MP4AddH264VideoTrack(
                        g_hMP4File, 90000, 90000 / 25, 1920, 1080,
                        pData[4+1],  // AVCProfileIndication
                        pData[4+2],  // profile_compat
                        pData[4+3],  // AVCLevelIndication
                        3);          // 4 bytes length before each NAL unit
                    
                    if (g_videoTrack == MP4_INVALID_TRACK_ID) {
                        printf("Failed to add video track\n");
                        continue;
                    }
                    
                    MP4SetVideoProfileLevel(g_hMP4File, 0x7F);
                    MP4AddH264SequenceParameterSet(g_hMP4File, g_videoTrack, pData+4, len-4);
                    s_bSPSWritten = HI_TRUE;
                }
                continue;
            }
            
            // 处理PPS数据包
            if (stStream->pstPack[j].DataType.enH264EType == H264E_NALU_PPS) {
                if (HI_FALSE == s_bPPSWritten) {
                    printf("Writing PPS data\n");
                    
                    // 检查数据长度是否足够
                    if (len <= 4) {
                        printf("PPS data too short\n");
                        continue;
                    }
                    
                    MP4AddH264PictureParameterSet(g_hMP4File, g_videoTrack, pData+4, len-4);
                    s_bPPSWritten = HI_TRUE;
                }
                continue;
            }
            
            // 确保SPS和PPS已写入
            if (HI_FALSE == s_bSPSWritten || HI_FALSE == s_bPPSWritten) {
                continue;
            }
            
            // 确定帧类型（I帧或非I帧）
            if (stStream->pstPack[j].DataType.enH264EType == 5 || 
                stStream->pstPack[j].DataType.enH264EType == H264E_NALU_ISLICE) {
                isSyncSample = 1;  // I帧
            } else {
                isSyncSample = 0;  // 非I帧
            }
            
            // 将NALU长度写入4字节头部
            pData[0] = (len - 4) >> 24;
            pData[1] = (len - 4) >> 16;
            pData[2] = (len - 4) >> 8;
            pData[3] = (len - 4);
            
            // 写入视频样本
            if (MP4WriteSample(g_hMP4File, g_videoTrack, pData, len, MP4_INVALID_DURATION, 0, isSyncSample) == 0) {
                printf("Failed to write video sample\n");
            }
            // printf("write video sample to mp4\n");
        }
    }
    // printf("g_bRecordingEnabled = %d, g_bIsRecording = %d\n",g_bRecordingEnabled, g_bIsRecording);
    // 如果停止录制，关闭文件
    if (HI_FALSE == g_bRecordingEnabled && HI_TRUE == g_bIsRecording) {
        printf("will close mp4File,g_hMP4File = %p\n",g_hMP4File);
        if (g_hMP4File != NULL) {
            printf("Stopping recording and closing MP4 file\n");
            MP4Close(g_hMP4File, 0);
            // MP4Close(g_hMP4File, MP4_CLOSE_DO_NOT_COMPUTE_BITRATE);  // 尝试使用其他关闭选项
            sync();  // 对于FAT文件系统，可以考虑添加sync调用，确保所有缓存写入磁盘
            g_hMP4File = NULL;
            g_videoTrack = 0;
            g_bIsRecording = HI_FALSE;
        }
    }

    return HI_SUCCESS;
}

/**
 * @brief 程序退出时的清理函数
 */
void CleanupRecording(void)
{
    // 关闭录制文件
    if (g_hMP4File != NULL) {
        printf("Program exiting, closing MP4 file\n");
        MP4Close(g_hMP4File, 0);
        g_hMP4File = NULL;
        g_videoTrack = 0;
        g_bIsRecording = HI_FALSE;
    }
}

/* 该函数调用一次处理一帧数据 */
HI_S32 SAMPLE_SAVE_VENC_MP4(VENC_STREAM_S *stStream)
{
	static int nRecordFlag = 0x00;// 记录标志，控制何时开始录制（0x00表示等待开始，0x1表示开始录制）
	static int recording = 0x1;// 录制状态，1表示正在录制，0表示停止录制
	static int spsflag = 0;// SPS参数集是否已写入标志
	static int ppsflag = 0;// PPS参数集是否已写入标志
	static MP4TrackId video = 0; // MP4文件中的视频轨道ID
	static MP4FileHandle hMP4File = NULL;// MP4文件句柄
	static char recordfish = 0x1;// 录制控制标志
	
	int j = 0;
	int len = 0;
	char *pData = NULL;
	char isSyncSample = 0;

	if(recordfish == 0x00){
		return 0;
	}

	if(hMP4File == NULL){
		hMP4File = MP4CreateEx("./test.mp4",0, 1, 1, 0, 0, 0, 0);			// 创建MP4文件
		if (hMP4File == MP4_INVALID_FILE_HANDLE)	{
			printf("open file fialed.\n");
			return -1;
		}
	
		MP4SetTimeScale(hMP4File, 90000);// 设置时间尺度为90kHz
	}

	if(recording && stStream->u32Seq > 25){			//跳过前25帧视频数据
		if(stStream->u32PackCount >= 3){			//从第一个I帧开始录制(当数据包数量大于等于3时)
			nRecordFlag = 1;
		}

		if(nRecordFlag){
			for(j = 0;j < stStream->u32PackCount;j++){
				len 	= stStream->pstPack[j].u32Len - stStream->pstPack[j].u32Offset;
				pData	= (stStream->pstPack[j].pu8Addr + stStream->pstPack[j].u32Offset);						
				//printf("len = %d\n",len);	
				/*处理SPS(序列参数集)数据*/
				if(stStream->pstPack[j].DataType.enH264EType == H264E_NALU_SPS){
					if(spsflag == 0x00){
						spsflag = 0x1;
						//sps
						printf("Write sps =================\n");	
	
	                    // 添加H.264视频轨道，设置分辨率为1920x1080，帧率为25fps
						video = MP4AddH264VideoTrack(hMP4File, 90000, 90000 / 25, 1920, 1080,
																pData[4+1], //sps[1] AVCProfileIndication
																pData[4+2], //sps[2] profile_compat
																pData[4+3], //sps[3] AVCLevelIndication
																3); // 4 bytes length before each NAL unit
							MP4SetVideoProfileLevel(hMP4File, 0x7F);
							MP4AddH264SequenceParameterSet(hMP4File, video, pData+4, len-4);										
					}
					
					continue;
				}
				/*处理PPS(图像参数集)数据*/
				if(stStream->pstPack[j].DataType.enH264EType == H264E_NALU_PPS){
					if(ppsflag == 0x00){
						ppsflag = 0x1;
						//дpps									
						printf("Write pps -------------------\n");										
						MP4AddH264PictureParameterSet(hMP4File, video, pData+4, len-4);
					}
					
					continue;
				}

				//isSyncSample = (stStream->pstPack[j].DataType.enH264EType == H264E_NALU_ISLICE)	?  (1) : (0);
				if(stStream->pstPack[j].DataType.enH264EType==5)
				{isSyncSample=1;}// I帧
				else 
				{isSyncSample=0;}// 非I帧
                // 将NALU长度写入4字节头部
				pData[0] = (len - 4) >> 24;
				pData[1] = (len - 4) >> 16;
				pData[2] = (len - 4) >> 8;
				pData[3] = len - 4; 							

				//printf("Write date type = %d  isSyncSample = %d\n",stStream->pstPack[j].DataType.enH264EType,isSyncSample);								
                //将视频帧写入MP4文件
				MP4WriteSample(hMP4File, video, pData, len , MP4_INVALID_DURATION, 0, isSyncSample);
			}					
		}
	}

	if((recording && stStream->u32Seq > 500)){
		recording = 0x00;
		printf("Close mp4 file\n");						
		MP4Close(hMP4File, 0);
		hMP4File = NULL;
		video = 0;
		recordfish = 0x00;
	}
}

HI_S32 SaveStream(PAYLOAD_TYPE_E enType,FILE *pFd, VENC_STREAM_S *pstStream)
{
    HI_S32 s32Ret;

    if (PT_H264 == enType)
    {
		SAVE_VENC_MP4(pstStream);
        //s32Ret = SAMPLE_COMM_VENC_SaveH264(pFd, pstStream);
    }

    return s32Ret;
}

static HI_VOID *VENC_GetVencStreamProc(HI_VOID *p)
{
    HI_S32 i = 0,j = 0;

    HI_S32 mycount;
    unsigned char* pStremData = NULL;
    int nSize = 0;

    HI_S32 s32ChnTotal;
    VENC_CHN_ATTR_S stVencChnAttr;
    SAMPLE_VENC_GETSTREAM_PARA_S *pstPara = HI_NULL;
    HI_S32 maxfd = 0;
    struct timeval TimeoutVal;
    fd_set read_fds;
    HI_U32 u32PictureCnt[VENC_MAX_CHN_NUM] = {0};
    HI_S32 VencFd[VENC_MAX_CHN_NUM];
    HI_CHAR aszFileName[VENC_MAX_CHN_NUM][FILE_NAME_LEN];
    HI_CHAR real_file_name[VENC_MAX_CHN_NUM][PATH_MAX];
    FILE* pFile[VENC_MAX_CHN_NUM] = {HI_NULL};
    HI_S32 fd[VENC_MAX_CHN_NUM] = {0};
    char szFilePostfix[10]; /* length set 10 */
    VENC_CHN_STATUS_S stStat;
    VENC_STREAM_S stStream;
    HI_S32 s32Ret;
    VENC_CHN VencChn;
    PAYLOAD_TYPE_E enPayLoadType[VENC_MAX_CHN_NUM];
    VENC_STREAM_BUF_INFO_S stStreamBufInfo[VENC_MAX_CHN_NUM];

    prctl(PR_SET_NAME, "GetVencStream", 0, 0, 0);

    pstPara = (SAMPLE_VENC_GETSTREAM_PARA_S *)p;
    s32ChnTotal = pstPara->s32Cnt;//1
    if (s32ChnTotal >= VENC_MAX_CHN_NUM) {
        EPT("input count invalid\n");
        return NULL;
    }
    for (i = 0; i < s32ChnTotal; i++) {
        /* decide the stream file name, and open file to save stream */
        VencChn = pstPara->VeChn[i];
        s32Ret = HI_MPI_VENC_GetChnAttr(VencChn, &stVencChnAttr);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("HI_MPI_VENC_GetChnAttr chn[%d] failed with %#x!\n", VencChn, s32Ret);
            return NULL;
        }
        enPayLoadType[i] = stVencChnAttr.stVencAttr.enType;

        s32Ret = VENC_GetFilePostfix(enPayLoadType[i], szFilePostfix, sizeof(szFilePostfix));
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("VENC_GetFilePostfix [%d] failed with %#x!\n", stVencChnAttr.stVencAttr.enType,s32Ret);
            return NULL;
        }
        VencFd[i] = HI_MPI_VENC_GetFd(VencChn);
        if (VencFd[i] < 0) {
            SAMPLE_PRT("HI_MPI_VENC_GetFd failed with %#x!\n", VencFd[i]);
            return NULL;
        }
        if (maxfd <= VencFd[i]) {
            maxfd = VencFd[i];
        }

        s32Ret = HI_MPI_VENC_GetStreamBufInfo(VencChn, &stStreamBufInfo[i]);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("HI_MPI_VENC_GetStreamBufInfo failed with %#x!\n", s32Ret);
            return (void *)HI_FAILURE;
        }
        SAMPLE_PRT("s32ChnTotal = %d,VencChn = %d,VencFd[%d] = %d\n",s32ChnTotal,VencChn,i,VencFd[i]);
    }
    
    while (HI_TRUE == pstPara->bThreadStart) {
        // FD_ZERO(&read_fds);
        // for (i = 0; i < s32ChnTotal; i++) {
        //     FD_SET(VencFd[i], &read_fds);
        // }

        // TimeoutVal.tv_sec = 2; /* 2 s */
        // TimeoutVal.tv_usec = 0;
        // for (i = 0; i < s32ChnTotal; i++) {
        //     SAMPLE_PRT("Listening on fds: %d\n", VencFd[i]);
        // }
        // s32Ret = select(maxfd + 1, &read_fds, NULL, NULL, &TimeoutVal);
        // if (s32Ret < 0) {
        //     SAMPLE_PRT("select failed!\n");
        //     break;
        // } 
        // else if (s32Ret == 0) {
        //     SAMPLE_PRT("get venc stream time out,VencChn = %d\n",VencChn);
        //     {
        //             (HI_VOID)memset_s(&stStream, sizeof(stStream), 0, sizeof(stStream));
        //             VencChn = pstPara->VeChn[0];
        //             SAMPLE_PRT("VencChn = %d\n",VencChn);
        //             s32Ret = HI_MPI_VENC_QueryStatus(VencChn, &stStat);
        //             if (s32Ret != HI_SUCCESS) {
        //                 SAMPLE_PRT("HI_MPI_VENC_QueryStatus chn[%d] failed with %#x!\n", VencChn, s32Ret);
        //                 break;
        //             }
        //             SAMPLE_PRT("编码通道[%d]有%d包数据\n",VencChn,stStat.u32CurPacks);
        //     }
        //     continue;
        // } 
        // else 
        {
            for (i = 0; i < s32ChnTotal; i++) 
            {
                // if (FD_ISSET(VencFd[i], &read_fds)) 
                {
                    /* step 1 : query how many packs in one-frame stream. */
                    (HI_VOID)memset_s(&stStream, sizeof(stStream), 0, sizeof(stStream));
                    VencChn = pstPara->VeChn[i];
                    s32Ret = HI_MPI_VENC_QueryStatus(VencChn, &stStat);
                    if (s32Ret != HI_SUCCESS) {
                        EPT("HI_MPI_VENC_QueryStatus chn[%d] failed with %#x!\n", VencChn, s32Ret);
                        break;
                    }
                    if (stStat.u32CurPacks == 0) {
                        usleep(10 * 1000);
                        // SAMPLE_PRT("编码通道[%d]Current frame is NULL!\n",VencChn);
                        continue;
                    }
                    // SAMPLE_PRT("编码通道[%d]有%d包数据\n",VencChn,stStat.u32CurPacks);
                    // g_fps += stStat.u32CurPacks;                  // 视频帧率统计
                    g_fps ++;                  // 视频帧率统计
                    /* step 3 : malloc corresponding number of pack nodes. */
                    stStream.pstPack = (VENC_PACK_S *)malloc(sizeof(VENC_PACK_S) * stStat.u32CurPacks);
                    if (stStream.pstPack == NULL) {
                        SAMPLE_PRT("malloc stream pack failed!\n");
                        break;
                    }
                    /* step 4 : call mpi to get one-frame stream */
                    stStream.u32PackCount = stStat.u32CurPacks;
                    s32Ret = HI_MPI_VENC_GetStream(VencChn, &stStream, HI_TRUE);
                    if (s32Ret != HI_SUCCESS) {
                        free(stStream.pstPack);
                        stStream.pstPack = NULL;
                        SAMPLE_PRT("HI_MPI_VENC_GetStream failed with %#x!\n", s32Ret);
                        break;
                    }
                    /* step 5 : save frame to file */
                    if(VencChn == 1)
                    {
                        for (j = 0; j < stStream.u32PackCount; j++) {
                            if(stStream.pstPack[j].DataType.enH264EType == H264E_NALU_SEI) continue;
                            if(stStream.pstPack[j].DataType.enH264EType == H265E_NALU_SEI) continue;

                            pStremData = (unsigned char*)stStream.pstPack[j].pu8Addr+stStream.pstPack[j].u32Offset;
                            nSize = stStream.pstPack[j].u32Len-stStream.pstPack[j].u32Offset;
                            /* 摄像头作为服务器 */
                            // if(g_rtsplive) {
                            //     rtsp_sever_tx_video(g_rtsplive, session, pStremData, nSize, stStream.pstPack[j].u64PTS);
                            // }
                            /* 摄像头作为客户端 */
                            if(g_rtsp_pc != NULL){
                                rtsp_client_tx_video(g_rtsp_pc,g_rtsp_ss,pStremData, nSize, stStream.pstPack[j].u64PTS);
                            }
                        }
                        SaveStream(PT_H264,NULL,&stStream);// 录制MP4文件
                    }
                    s32Ret = HI_MPI_VENC_ReleaseStream(VencChn, &stStream);
                    if (s32Ret != HI_SUCCESS) {
                        SAMPLE_PRT("HI_MPI_VENC_ReleaseStream failed!\n");
                        free(stStream.pstPack);
                        stStream.pstPack = NULL;
                        break;
                    }

                    free(stStream.pstPack);
                    stStream.pstPack = NULL;
                    u32PictureCnt[i]++;
                }
            }
        }
    }
    pstPara->bThreadStart = HI_FALSE;
    return NULL;
}














HI_S32 VENC_StartGetStream(VENC_CHN VeChn[], HI_S32 s32Cnt)
{
    HI_S32 i;

    if (VeChn == NULL) {
        EPT("VeChn null pointer\n");
        return HI_FAILURE;
    }
    gs_stPara.bThreadStart = HI_TRUE;
    gs_stPara.s32Cnt = s32Cnt;//1
    for (i = 0; i < s32Cnt && i < VENC_MAX_CHN_NUM; i++) {
        // gs_stPara.VeChn[i] = 2;
        gs_stPara.VeChn[i] = VeChn[i];
    }
    return pthread_create(&gs_VencPid, 0, VENC_GetVencStreamProc, (HI_VOID *)&gs_stPara);
    
}

static HI_S32 SAMPLE_COMM_VENC_CloseReEncode(VENC_CHN VencChn)
{
    HI_S32 s32Ret;
    VENC_RC_PARAM_S stRcParam;
    VENC_CHN_ATTR_S stChnAttr;

    s32Ret = HI_MPI_VENC_GetChnAttr(VencChn, &stChnAttr);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("GetChnAttr failed!\n");
        return HI_FAILURE;
    }

    s32Ret = HI_MPI_VENC_GetRcParam(VencChn, &stRcParam);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("GetRcParam failed!\n");
        return HI_FAILURE;
    }

    if (VENC_RC_MODE_H264CBR == stChnAttr.stRcAttr.enRcMode) {
        stRcParam.stParamH264Cbr.s32MaxReEncodeTimes = 0;
    } else if (VENC_RC_MODE_H264VBR == stChnAttr.stRcAttr.enRcMode) {
        stRcParam.stParamH264Vbr.s32MaxReEncodeTimes = 0;
    } else if (VENC_RC_MODE_H265CBR == stChnAttr.stRcAttr.enRcMode) {
        stRcParam.stParamH265Cbr.s32MaxReEncodeTimes = 0;
    } else if (VENC_RC_MODE_H265VBR == stChnAttr.stRcAttr.enRcMode) {
        stRcParam.stParamH265Vbr.s32MaxReEncodeTimes = 0;
    } else {
        return HI_SUCCESS;
    }
    s32Ret = HI_MPI_VENC_SetRcParam(VencChn, &stRcParam);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("SetRcParam failed!\n");
        return HI_FAILURE;
    }
    return HI_SUCCESS;
}

HI_S32 VENC_Create(VENC_CHN VencChn, PAYLOAD_TYPE_E enType, PIC_SIZE_E enSize, SAMPLE_RC_E enRcMode,
    HI_U32 u32Profile, HI_BOOL bRcnRefShareBuf, VENC_GOP_ATTR_S *pstGopAttr)
{
    HI_S32 s32Ret;
    SIZE_S stPicSize;
    VENC_CHN_ATTR_S stVencChnAttr;
    VENC_ATTR_JPEG_S stJpegAttr;
    SAMPLE_VI_CONFIG_S stViConfig;
    HI_U32 u32FrameRate;
    HI_U32 u32StatTime;
    HI_U32 u32Gop = 30; /* default set 30 */

    if (pstGopAttr == NULL) {
        SAMPLE_PRT("pstGopAttr is null!\n");
        return HI_FAILURE;
    }

    s32Ret = SAMPLE_COMM_SYS_GetPicSize(enSize, &stPicSize);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Get picture size failed!\n");
        return HI_FAILURE;
    }

    SAMPLE_COMM_VI_GetSensorInfo(&stViConfig);
    if (stViConfig.astViInfo[0].stSnsInfo.enSnsType == SAMPLE_SNS_TYPE_BUTT) {
        SAMPLE_PRT("Not set SENSOR%d_TYPE !\n", 0);
        return HI_FAILURE;
    }
    s32Ret = SAMPLE_COMM_VI_GetFrameRateBySensor(stViConfig.astViInfo[0].stSnsInfo.enSnsType, &u32FrameRate);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("SAMPLE_COMM_VI_GetFrameRateBySensor failed!\n");
        return s32Ret;
    }

    /* step 1:  Create Venc Channel */
    stVencChnAttr.stVencAttr.enType = enType;
    stVencChnAttr.stVencAttr.u32MaxPicWidth = stPicSize.u32Width;
    stVencChnAttr.stVencAttr.u32MaxPicHeight = stPicSize.u32Height;
    stVencChnAttr.stVencAttr.u32PicWidth = stPicSize.u32Width;   /* the picture width */
    stVencChnAttr.stVencAttr.u32PicHeight = stPicSize.u32Height; /* the picture height */

    if (enType == PT_MJPEG || enType == PT_JPEG) {
        stVencChnAttr.stVencAttr.u32BufSize =
            HI_ALIGN_UP(stPicSize.u32Width, 16) * HI_ALIGN_UP(stPicSize.u32Height, 16); /* 16 align */
    } else {
        stVencChnAttr.stVencAttr.u32BufSize =
            HI_ALIGN_UP(stPicSize.u32Width * stPicSize.u32Height * 3 / 4, 64); /* * 3 / 4, 64 align */
    }
    stVencChnAttr.stVencAttr.u32Profile = u32Profile;
    stVencChnAttr.stVencAttr.bByFrame = HI_TRUE; /* get stream mode is slice mode or frame mode? */

    if (pstGopAttr->enGopMode == VENC_GOPMODE_SMARTP) {
        u32StatTime = pstGopAttr->stSmartP.u32BgInterval / u32Gop;
    } else {
        u32StatTime = 1;
    }

    switch (enType) {
        case PT_H265: {
            if (enRcMode == SAMPLE_RC_CBR) {
                VENC_H265_CBR_S stH265Cbr;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H265CBR;
                stH265Cbr.u32Gop = u32Gop;
                stH265Cbr.u32StatTime = u32StatTime;       /* stream rate statics time(s) */
                stH265Cbr.u32SrcFrameRate = u32FrameRate;  /* input (vi) frame rate */
                stH265Cbr.fr32DstFrameRate = u32FrameRate; /* target frame rate */
                switch (enSize) {
                    case PIC_720P:
                        stH265Cbr.u32BitRate = PER_UNIT * 2 + PER_UNIT * u32FrameRate / FPS_30; /* 2M + 1M */
                        break;
                    case PIC_1080P:
                        stH265Cbr.u32BitRate = PER_UNIT * 2 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 2M + 2M */
                        break;
                    case PIC_2592x1944:
                        stH265Cbr.u32BitRate = PER_UNIT * 3 + PER_UNIT * 3 * u32FrameRate / FPS_30; /* 3M + 3M */
                        break;
                    case PIC_3840x2160:
                        stH265Cbr.u32BitRate = PER_UNIT * 5 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 5M + 5M */
                        break;
                    default:
                        stH265Cbr.u32BitRate = PER_UNIT * 15 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 15M + 2M */
                        break;
                }
                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH265Cbr, sizeof(VENC_H265_CBR_S), &stH265Cbr,
                    sizeof(VENC_H265_CBR_S));
            } else if (enRcMode == SAMPLE_RC_FIXQP) {
                VENC_H265_FIXQP_S stH265FixQp;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H265FIXQP;
                stH265FixQp.u32Gop = u32Gop;
                stH265FixQp.u32SrcFrameRate = u32FrameRate;
                stH265FixQp.fr32DstFrameRate = u32FrameRate;
                stH265FixQp.u32IQp = 25; /* set 25 */
                stH265FixQp.u32PQp = 30; /* set 30 */
                stH265FixQp.u32BQp = 32; /* set 32 */
                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH265FixQp, sizeof(VENC_H265_FIXQP_S), &stH265FixQp,
                    sizeof(VENC_H265_FIXQP_S));
            } else if (enRcMode == SAMPLE_RC_VBR) {
                VENC_H265_VBR_S stH265Vbr;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H265VBR;
                stH265Vbr.u32Gop = u32Gop;
                stH265Vbr.u32StatTime = u32StatTime;
                stH265Vbr.u32SrcFrameRate = u32FrameRate;
                stH265Vbr.fr32DstFrameRate = u32FrameRate;
                switch (enSize) {
                    case PIC_720P:
                        stH265Vbr.u32MaxBitRate = PER_UNIT * 2 + PER_UNIT * u32FrameRate / FPS_30; /* 2M + 1M */
                        break;
                    case PIC_1080P:
                        stH265Vbr.u32MaxBitRate = PER_UNIT * 2 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 2M + 2M */
                        break;
                    case PIC_2592x1944:
                        stH265Vbr.u32MaxBitRate = PER_UNIT * 3 + PER_UNIT * 3 * u32FrameRate / FPS_30; /* 3M + 3M */
                        break;
                    case PIC_3840x2160:
                        stH265Vbr.u32MaxBitRate = PER_UNIT * 5 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 5M + 5M */
                        break;
                    default:
                        stH265Vbr.u32MaxBitRate = PER_UNIT * 15 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 15M + 2M */
                        break;
                }
                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH265Vbr, sizeof(VENC_H265_VBR_S), &stH265Vbr,
                    sizeof(VENC_H265_VBR_S));
            } else if (enRcMode == SAMPLE_RC_AVBR) {
                VENC_H265_AVBR_S stH265AVbr;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H265AVBR;
                stH265AVbr.u32Gop = u32Gop;
                stH265AVbr.u32StatTime = u32StatTime;
                stH265AVbr.u32SrcFrameRate = u32FrameRate;
                stH265AVbr.fr32DstFrameRate = u32FrameRate;
                switch (enSize) {
                    case PIC_720P:
                        stH265AVbr.u32MaxBitRate = PER_UNIT * 2 + PER_UNIT * u32FrameRate / FPS_30; /* 2M + 1M */
                        break;
                    case PIC_1080P:
                        stH265AVbr.u32MaxBitRate = PER_UNIT * 2 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 2M + 2M */
                        break;
                    case PIC_2592x1944:
                        stH265AVbr.u32MaxBitRate = PER_UNIT * 3 + PER_UNIT * 3 * u32FrameRate / FPS_30; /* 3M + 3M */
                        break;
                    case PIC_3840x2160:
                        stH265AVbr.u32MaxBitRate = PER_UNIT * 5 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 5M + 5M */
                        break;
                    default:
                        stH265AVbr.u32MaxBitRate = PER_UNIT * 15 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 15M + 2M */
                        break;
                }
                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH265AVbr, sizeof(VENC_H265_AVBR_S), &stH265AVbr,
                    sizeof(VENC_H265_AVBR_S));
            } else if (enRcMode == SAMPLE_RC_QVBR) {
                VENC_H265_QVBR_S stH265QVbr;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H265QVBR;
                stH265QVbr.u32Gop = u32Gop;
                stH265QVbr.u32StatTime = u32StatTime;
                stH265QVbr.u32SrcFrameRate = u32FrameRate;
                stH265QVbr.fr32DstFrameRate = u32FrameRate;
                switch (enSize) {
                    case PIC_720P:
                        stH265QVbr.u32TargetBitRate =
                            PER_UNIT * 2 + PER_UNIT * u32FrameRate / FPS_30; /* 2M + 1M */
                        break;
                    case PIC_1080P:
                        stH265QVbr.u32TargetBitRate =
                            PER_UNIT * 2 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 2M + 2M */
                        break;
                    case PIC_2592x1944:
                        stH265QVbr.u32TargetBitRate =
                            PER_UNIT * 3 + PER_UNIT * 3 * u32FrameRate / FPS_30; /* 3M + 3M */
                        break;
                    case PIC_3840x2160:
                        stH265QVbr.u32TargetBitRate =
                            PER_UNIT * 5 + PER_UNIT * 5  * u32FrameRate / FPS_30; /* 5M + 5M */
                        break;
                    default:
                        stH265QVbr.u32TargetBitRate =
                            PER_UNIT * 15 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 15M + 2M */
                        break;
                }
                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH265QVbr, sizeof(VENC_H265_QVBR_S), &stH265QVbr,
                    sizeof(VENC_H265_QVBR_S));
            } else if (enRcMode == SAMPLE_RC_CVBR) {
                VENC_H265_CVBR_S stH265CVbr;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H265CVBR;
                stH265CVbr.u32Gop = u32Gop;
                stH265CVbr.u32StatTime = u32StatTime;
                stH265CVbr.u32SrcFrameRate = u32FrameRate;
                stH265CVbr.fr32DstFrameRate = u32FrameRate;
                stH265CVbr.u32LongTermStatTime = 1;
                stH265CVbr.u32ShortTermStatTime = u32StatTime;
                switch (enSize) {
                    case PIC_720P:
                        stH265CVbr.u32MaxBitRate = PER_UNIT * 3 + PER_UNIT * u32FrameRate / FPS_30; /* 3M + 1M */
                        stH265CVbr.u32LongTermMaxBitrate =
                            PER_UNIT * 2 + PER_UNIT * u32FrameRate / FPS_30; /* 2M + 1M */
                        stH265CVbr.u32LongTermMinBitrate = 512; /* 512kbps */
                        break;
                    case PIC_1080P:
                        stH265CVbr.u32MaxBitRate = PER_UNIT * 2 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 2M + 2M */
                        stH265CVbr.u32LongTermMaxBitrate =
                            PER_UNIT * 2 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 2M + 2M */
                        stH265CVbr.u32LongTermMinBitrate = PER_UNIT;
                        break;
                    case PIC_2592x1944:
                        stH265CVbr.u32MaxBitRate = PER_UNIT * 4 + PER_UNIT * 3 * u32FrameRate / FPS_30; /* 4M + 3M */
                        stH265CVbr.u32LongTermMaxBitrate =
                            PER_UNIT * 3 + PER_UNIT * 3 * u32FrameRate / FPS_30; /* 3M + 3M */
                        stH265CVbr.u32LongTermMinBitrate = PER_UNIT * 2; /* 2M */
                        break;
                    case PIC_3840x2160:
                        stH265CVbr.u32MaxBitRate = PER_UNIT * 8 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 8M + 5M */
                        stH265CVbr.u32LongTermMaxBitrate =
                            PER_UNIT * 5 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 5M + 5M */
                        stH265CVbr.u32LongTermMinBitrate = PER_UNIT * 3; /* 3M */
                        break;
                    default:
                        stH265CVbr.u32MaxBitRate = PER_UNIT * 24 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 24M + 5M */
                        stH265CVbr.u32LongTermMaxBitrate =
                            PER_UNIT * 15 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 15M + 2M */
                        stH265CVbr.u32LongTermMinBitrate = PER_UNIT * 5; /* 5M */
                        break;
                }
                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH265CVbr, sizeof(VENC_H265_CVBR_S), &stH265CVbr,
                    sizeof(VENC_H265_CVBR_S));
            } else if (enRcMode == SAMPLE_RC_QPMAP) {
                VENC_H265_QPMAP_S stH265QpMap;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H265QPMAP;
                stH265QpMap.u32Gop = u32Gop;
                stH265QpMap.u32StatTime = u32StatTime;
                stH265QpMap.u32SrcFrameRate = u32FrameRate;
                stH265QpMap.fr32DstFrameRate = u32FrameRate;
                stH265QpMap.enQpMapMode = VENC_RC_QPMAP_MODE_MEANQP;
                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH265QpMap, sizeof(VENC_H265_QPMAP_S), &stH265QpMap,
                    sizeof(VENC_H265_QPMAP_S));
            } else {
                SAMPLE_PRT("%s,%d,enRcMode(%d) not support\n", __FUNCTION__, __LINE__, enRcMode);
                return HI_FAILURE;
            }
            stVencChnAttr.stVencAttr.stAttrH265e.bRcnRefShareBuf = bRcnRefShareBuf;
            break;
        }
        case PT_H264: {
            if (enRcMode == SAMPLE_RC_CBR) {
                VENC_H264_CBR_S stH264Cbr;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H264CBR;
                stH264Cbr.u32Gop = u32Gop;                 /* the interval of IFrame */
                stH264Cbr.u32StatTime = u32StatTime;       /* stream rate statics time(s) */
                stH264Cbr.u32SrcFrameRate = u32FrameRate;  /* input (vi) frame rate */
                stH264Cbr.fr32DstFrameRate = u32FrameRate; /* target frame rate */
                switch (enSize) {
                    case PIC_720P:
                        stH264Cbr.u32BitRate = PER_UNIT * 3 + PER_UNIT * u32FrameRate / FPS_30; /* 3M + 1M */
                        break;
                    case PIC_1080P:
                        stH264Cbr.u32BitRate = PER_UNIT * 2 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 2M + 2M */
                        break;
                    case PIC_2592x1944:
                        stH264Cbr.u32BitRate = PER_UNIT * 4 + PER_UNIT * 3 * u32FrameRate / FPS_30; /* 4M + 3M */
                        break;
                    case PIC_3840x2160:
                        stH264Cbr.u32BitRate = PER_UNIT * 8 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 8M + 5M */
                        break;
                    default:
                        stH264Cbr.u32BitRate = PER_UNIT * 24 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 24M + 5M */
                        break;
                }

                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH264Cbr, sizeof(VENC_H264_CBR_S), &stH264Cbr,
                    sizeof(VENC_H264_CBR_S));
            } else if (enRcMode == SAMPLE_RC_FIXQP) {
                VENC_H264_FIXQP_S stH264FixQp;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H264FIXQP;
                stH264FixQp.u32Gop = u32Gop;
                stH264FixQp.u32SrcFrameRate = u32FrameRate;
                stH264FixQp.fr32DstFrameRate = u32FrameRate;
                stH264FixQp.u32IQp = 25; /* set 25 */
                stH264FixQp.u32PQp = 30; /* set 30 */
                stH264FixQp.u32BQp = 32; /* set 32 */
                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH264FixQp, sizeof(VENC_H264_FIXQP_S), &stH264FixQp,
                    sizeof(VENC_H264_FIXQP_S));
            } else if (enRcMode == SAMPLE_RC_VBR) {
                VENC_H264_VBR_S stH264Vbr;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H264VBR;
                stH264Vbr.u32Gop = u32Gop;
                stH264Vbr.u32StatTime = u32StatTime;
                stH264Vbr.u32SrcFrameRate = u32FrameRate;
                stH264Vbr.fr32DstFrameRate = u32FrameRate;
                switch (enSize) {
                    case PIC_360P:
                        stH264Vbr.u32MaxBitRate = PER_UNIT * 2 + PER_UNIT * u32FrameRate / FPS_30; /* 2M + 1M */
                        break;
                    case PIC_720P:
                        stH264Vbr.u32MaxBitRate = PER_UNIT * 2 + PER_UNIT * u32FrameRate / FPS_30; /* 2M + 1M */
                        break;
                    case PIC_1080P:
                        stH264Vbr.u32MaxBitRate = PER_UNIT * 2 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 2M + 2M */
                        break;
                    case PIC_2592x1944:
                        stH264Vbr.u32MaxBitRate = PER_UNIT * 3 + PER_UNIT * 3 * u32FrameRate / FPS_30; /* 3M + 3M */
                        break;
                    case PIC_3840x2160:
                        stH264Vbr.u32MaxBitRate = PER_UNIT * 5 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 5M + 5M */
                        break;
                    default:
                        stH264Vbr.u32MaxBitRate = PER_UNIT * 15 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 15M + 2M */
                        break;
                }
                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH264Vbr, sizeof(VENC_H264_VBR_S), &stH264Vbr,
                    sizeof(VENC_H264_VBR_S));
            } else if (enRcMode == SAMPLE_RC_AVBR) {
                VENC_H264_VBR_S stH264AVbr;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H264AVBR;
                stH264AVbr.u32Gop = u32Gop;
                stH264AVbr.u32StatTime = u32StatTime;
                stH264AVbr.u32SrcFrameRate = u32FrameRate;
                stH264AVbr.fr32DstFrameRate = u32FrameRate;
                switch (enSize) {
                    case PIC_360P:
                        stH264AVbr.u32MaxBitRate = PER_UNIT * 2 + PER_UNIT * u32FrameRate / FPS_30; /* 2M + 1M */
                        break;
                    case PIC_720P:
                        stH264AVbr.u32MaxBitRate = PER_UNIT * 2 + PER_UNIT * u32FrameRate / FPS_30; /* 2M + 1M */
                        break;
                    case PIC_1080P:
                        stH264AVbr.u32MaxBitRate = PER_UNIT * 2 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 2M + 2M */
                        break;
                    case PIC_2592x1944:
                        stH264AVbr.u32MaxBitRate = PER_UNIT * 3 + PER_UNIT * 3 * u32FrameRate / FPS_30; /* 3M + 3M */
                        break;
                    case PIC_3840x2160:
                        stH264AVbr.u32MaxBitRate = PER_UNIT * 5 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 5M + 5M */
                        break;
                    default:
                        stH264AVbr.u32MaxBitRate = PER_UNIT * 15 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 15M + 2M */
                        break;
                }
                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH264AVbr, sizeof(VENC_H264_AVBR_S), &stH264AVbr,
                    sizeof(VENC_H264_AVBR_S));
            } else if (enRcMode == SAMPLE_RC_QVBR) {
                VENC_H264_QVBR_S stH264QVbr;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H264QVBR;
                stH264QVbr.u32Gop = u32Gop;
                stH264QVbr.u32StatTime = u32StatTime;
                stH264QVbr.u32SrcFrameRate = u32FrameRate;
                stH264QVbr.fr32DstFrameRate = u32FrameRate;
                switch (enSize) {
                    case PIC_360P:
                        stH264QVbr.u32TargetBitRate =
                            PER_UNIT * 2 + PER_UNIT * u32FrameRate / FPS_30; /* 2M + 1M */
                        break;
                    case PIC_720P:
                        stH264QVbr.u32TargetBitRate =
                            PER_UNIT * 2 + PER_UNIT * u32FrameRate / FPS_30; /* 2M + 1M */
                        break;
                    case PIC_1080P:
                        stH264QVbr.u32TargetBitRate =
                            PER_UNIT * 2 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 2M + 2M */
                        break;
                    case PIC_2592x1944:
                        stH264QVbr.u32TargetBitRate =
                            PER_UNIT * 3 + PER_UNIT * 3 * u32FrameRate / FPS_30; /* 3M + 3M */
                        break;
                    case PIC_3840x2160:
                        stH264QVbr.u32TargetBitRate =
                            PER_UNIT * 5 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 5M + 5M */
                        break;
                    default:
                        stH264QVbr.u32TargetBitRate =
                            PER_UNIT * 15 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 15M + 2M */
                        break;
                }
                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH264QVbr, sizeof(VENC_H264_QVBR_S), &stH264QVbr,
                    sizeof(VENC_H264_QVBR_S));
            } else if (enRcMode == SAMPLE_RC_CVBR) {
                VENC_H264_CVBR_S stH264CVbr;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H264CVBR;
                stH264CVbr.u32Gop = u32Gop;
                stH264CVbr.u32StatTime = u32StatTime;
                stH264CVbr.u32SrcFrameRate = u32FrameRate;
                stH264CVbr.fr32DstFrameRate = u32FrameRate;
                stH264CVbr.u32LongTermStatTime = 1;
                stH264CVbr.u32ShortTermStatTime = u32StatTime;
                switch (enSize) {
                    case PIC_720P:
                        stH264CVbr.u32MaxBitRate = PER_UNIT * 3 + PER_UNIT * u32FrameRate / FPS_30; /* 3M + 2M */
                        stH264CVbr.u32LongTermMaxBitrate = PER_UNIT * 2 + PER_UNIT * u32FrameRate / FPS_30;
                        stH264CVbr.u32LongTermMinBitrate = 512; /* 512kbps */
                        break;
                    case PIC_1080P:
                        stH264CVbr.u32MaxBitRate = PER_UNIT * 2 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 2M + 2M */
                        stH264CVbr.u32LongTermMaxBitrate = PER_UNIT * 2 + PER_UNIT * 2 * u32FrameRate / FPS_30;
                        stH264CVbr.u32LongTermMinBitrate = PER_UNIT;
                        break;
                    case PIC_2592x1944:
                        stH264CVbr.u32MaxBitRate = PER_UNIT * 4 + PER_UNIT * 3 * u32FrameRate / FPS_30; /* 4M + 3M */
                        stH264CVbr.u32LongTermMaxBitrate = PER_UNIT * 3 + PER_UNIT * 3 * u32FrameRate / FPS_30;
                        stH264CVbr.u32LongTermMinBitrate = PER_UNIT * 2; /* 2M */
                        break;
                    case PIC_3840x2160:
                        stH264CVbr.u32MaxBitRate = PER_UNIT * 8 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 8M + 5M */
                        stH264CVbr.u32LongTermMaxBitrate = PER_UNIT * 5 + PER_UNIT * 5 * u32FrameRate / FPS_30;
                        stH264CVbr.u32LongTermMinBitrate = PER_UNIT * 3; /* 3M */
                        break;
                    default:
                        stH264CVbr.u32MaxBitRate = PER_UNIT * 24 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 24M + 5M */
                        stH264CVbr.u32LongTermMaxBitrate =
                            PER_UNIT * 15 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 15M + 2M */
                        stH264CVbr.u32LongTermMinBitrate = PER_UNIT * 5; /* 5M */
                        break;
                }
                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH264CVbr, sizeof(VENC_H264_CVBR_S), &stH264CVbr,
                    sizeof(VENC_H264_CVBR_S));
            } else if (enRcMode == SAMPLE_RC_QPMAP) {
                VENC_H264_QPMAP_S stH264QpMap;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_H264QPMAP;
                stH264QpMap.u32Gop = u32Gop;
                stH264QpMap.u32StatTime = u32StatTime;
                stH264QpMap.u32SrcFrameRate = u32FrameRate;
                stH264QpMap.fr32DstFrameRate = u32FrameRate;
                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stH264QpMap, sizeof(VENC_H264_QPMAP_S), &stH264QpMap,
                    sizeof(VENC_H264_QPMAP_S));
            } else {
                SAMPLE_PRT("%s,%d,enRcMode(%d) not support\n", __FUNCTION__, __LINE__, enRcMode);
                return HI_FAILURE;
            }
            stVencChnAttr.stVencAttr.stAttrH264e.bRcnRefShareBuf = bRcnRefShareBuf;
                break;
        }
        case PT_MJPEG: {
            if (enRcMode == SAMPLE_RC_FIXQP) {
                VENC_MJPEG_FIXQP_S stMjpegeFixQp;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_MJPEGFIXQP;
                stMjpegeFixQp.u32Qfactor = 95; /* set 95 */
                stMjpegeFixQp.u32SrcFrameRate = u32FrameRate;
                stMjpegeFixQp.fr32DstFrameRate = u32FrameRate;

                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stMjpegFixQp, sizeof(VENC_MJPEG_FIXQP_S), &stMjpegeFixQp,
                    sizeof(VENC_MJPEG_FIXQP_S));
            } else if (enRcMode == SAMPLE_RC_CBR) {
                VENC_MJPEG_CBR_S stMjpegeCbr;

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_MJPEGCBR;
                stMjpegeCbr.u32StatTime = u32StatTime;
                stMjpegeCbr.u32SrcFrameRate = u32FrameRate;
                stMjpegeCbr.fr32DstFrameRate = u32FrameRate;
                switch (enSize) {
                    case PIC_360P:
                        stMjpegeCbr.u32BitRate = PER_UNIT * 3 + PER_UNIT * u32FrameRate / FPS_30; /* 3M + 1M */
                        break;
                    case PIC_720P:
                        stMjpegeCbr.u32BitRate = PER_UNIT * 5 + PER_UNIT * u32FrameRate / FPS_30; /* 5M + 1M */
                        break;
                    case PIC_1080P:
                        stMjpegeCbr.u32BitRate = PER_UNIT * 8 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 8M + 2M */
                        break;
                    case PIC_2592x1944:
                        stMjpegeCbr.u32BitRate = PER_UNIT * 20 + PER_UNIT * 3 * u32FrameRate / FPS_30; /* 20M + 3M */
                        break;
                    case PIC_3840x2160:
                        stMjpegeCbr.u32BitRate = PER_UNIT * 25 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 25M + 5M */
                        break;
                    default:
                        stMjpegeCbr.u32BitRate = PER_UNIT * 20 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 20M + 2M */
                        break;
                }

                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stMjpegCbr, sizeof(VENC_MJPEG_CBR_S), &stMjpegeCbr,
                    sizeof(VENC_MJPEG_CBR_S));
            } else if ((enRcMode == SAMPLE_RC_VBR) || (enRcMode == SAMPLE_RC_AVBR) || (enRcMode == SAMPLE_RC_QVBR) ||
                (enRcMode == SAMPLE_RC_CVBR)) {
                VENC_MJPEG_VBR_S stMjpegVbr;

                if (enRcMode == SAMPLE_RC_AVBR) {
                    SAMPLE_PRT("Mjpege not support AVBR, so change rcmode to VBR!\n");
                }

                stVencChnAttr.stRcAttr.enRcMode = VENC_RC_MODE_MJPEGVBR;
                stMjpegVbr.u32StatTime = u32StatTime;
                stMjpegVbr.u32SrcFrameRate = u32FrameRate;
                stMjpegVbr.fr32DstFrameRate = 5; /* output 5fps */

                switch (enSize) {
                    case PIC_360P:
                        stMjpegVbr.u32MaxBitRate = PER_UNIT * 3 + PER_UNIT * u32FrameRate / FPS_30; /* 3M + 1M */
                        break;
                    case PIC_720P:
                        stMjpegVbr.u32MaxBitRate = PER_UNIT * 5 + PER_UNIT * u32FrameRate / FPS_30; /* 5M + 1M */
                        break;
                    case PIC_1080P:
                        stMjpegVbr.u32MaxBitRate = PER_UNIT * 8 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 8M + 2M */
                        break;
                    case PIC_2592x1944:
                        stMjpegVbr.u32MaxBitRate = PER_UNIT * 20 + PER_UNIT * 3 * u32FrameRate / FPS_30; /* 20M + 3M */
                        break;
                    case PIC_3840x2160:
                        stMjpegVbr.u32MaxBitRate = PER_UNIT * 25 + PER_UNIT * 5 * u32FrameRate / FPS_30; /* 25M + 5M */
                        break;
                    default:
                        stMjpegVbr.u32MaxBitRate = PER_UNIT * 20 + PER_UNIT * 2 * u32FrameRate / FPS_30; /* 20M + 2M */
                        break;
                }

                (hi_void)memcpy_s(&stVencChnAttr.stRcAttr.stMjpegVbr, sizeof(VENC_MJPEG_VBR_S), &stMjpegVbr,
                    sizeof(VENC_MJPEG_VBR_S));
            } else {
                SAMPLE_PRT("can't support other mode(%d) in this version!\n", enRcMode);
                return HI_FAILURE;
            }
            break;
        }
        case PT_JPEG:
            stJpegAttr.bSupportDCF = HI_FALSE;
            stJpegAttr.stMPFCfg.u8LargeThumbNailNum = 0;
            stJpegAttr.enReceiveMode = VENC_PIC_RECEIVE_SINGLE;
            (hi_void)memcpy_s(&stVencChnAttr.stVencAttr.stAttrJpege, sizeof(VENC_ATTR_JPEG_S), &stJpegAttr,
                sizeof(VENC_ATTR_JPEG_S));
            break;
        default:
            SAMPLE_PRT("can't support this enType (%d) in this version!\n", enType);
            return HI_ERR_VENC_NOT_SUPPORT;
    }

    if (enType == PT_MJPEG || enType == PT_JPEG) {
        stVencChnAttr.stGopAttr.enGopMode = VENC_GOPMODE_NORMALP;
        stVencChnAttr.stGopAttr.stNormalP.s32IPQpDelta = 0;
    } else {
        (hi_void)memcpy_s(&stVencChnAttr.stGopAttr, sizeof(VENC_GOP_ATTR_S), pstGopAttr, sizeof(VENC_GOP_ATTR_S));
        if ((pstGopAttr->enGopMode == VENC_GOPMODE_BIPREDB) && (enType == PT_H264)) {
            if (stVencChnAttr.stVencAttr.u32Profile == 0) {
                stVencChnAttr.stVencAttr.u32Profile = 1;
                SAMPLE_PRT("H.264 base profile not support BIPREDB, so change profile to main profile!\n");
            }
        }

        if ((stVencChnAttr.stRcAttr.enRcMode == VENC_RC_MODE_H264QPMAP) ||
            (stVencChnAttr.stRcAttr.enRcMode == VENC_RC_MODE_H265QPMAP)) {
            if (pstGopAttr->enGopMode == VENC_GOPMODE_ADVSMARTP) {
                stVencChnAttr.stGopAttr.enGopMode = VENC_GOPMODE_SMARTP;
                SAMPLE_PRT("advsmartp not support QPMAP, so change gopmode to smartp!\n");
            }
        }
    }

    s32Ret = HI_MPI_VENC_CreateChn(VencChn, &stVencChnAttr);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("HI_MPI_VENC_CreateChn [%d] failed with %#x! ===\n", VencChn, s32Ret);
        return s32Ret;
    }

    s32Ret = SAMPLE_COMM_VENC_CloseReEncode(VencChn);
    if (s32Ret != HI_SUCCESS) {
        HI_MPI_VENC_DestroyChn(VencChn);
        return s32Ret;
    }

    return HI_SUCCESS;
}

HI_S32 VENC_CheckSensor(SAMPLE_SNS_TYPE_E   enSnsType,SIZE_S  stSize)
{
    HI_S32 s32Ret;
    SIZE_S          stSnsSize;
    PIC_SIZE_E      enSnsSize;

    s32Ret = SAMPLE_COMM_VI_GetSizeBySensor(enSnsType, &enSnsSize);//enSnsSize = PIC_2592x1536
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_VI_GetSizeBySensor failed!\n");
        return s32Ret;
    }
    s32Ret = SAMPLE_COMM_SYS_GetPicSize(enSnsSize, &stSnsSize);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_SYS_GetPicSize failed!\n");
        return s32Ret;
    }

    if((stSnsSize.u32Width < stSize.u32Width) || (stSnsSize.u32Height < stSize.u32Height))
    {
        SAMPLE_PRT("Sensor size is (%d,%d), but encode chnl is (%d,%d) !\n",stSnsSize.u32Width,stSnsSize.u32Height,stSize.u32Width,stSize.u32Height);
        return HI_FAILURE;
    }

    return HI_SUCCESS;
}

HI_S32 VENC_ModifyResolution(SAMPLE_SNS_TYPE_E   enSnsType,PIC_SIZE_E *penSize,SIZE_S *pstSize)
{
    HI_S32 s32Ret;
    SIZE_S          stSnsSize;
    PIC_SIZE_E      enSnsSize;

    s32Ret = SAMPLE_COMM_VI_GetSizeBySensor(enSnsType, &enSnsSize);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_VI_GetSizeBySensor failed!\n");
        return s32Ret;
    }
    s32Ret = SAMPLE_COMM_SYS_GetPicSize(enSnsSize, &stSnsSize);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("SAMPLE_COMM_SYS_GetPicSize failed!\n");
        return s32Ret;
    }

    *penSize = enSnsSize;
    pstSize->u32Width  = stSnsSize.u32Width;
    pstSize->u32Height = stSnsSize.u32Height;

    return HI_SUCCESS;
}

HI_S32 VENC_StopGetStream(void)
{
    if (HI_TRUE == gs_stPara.bThreadStart) {
        gs_stPara.bThreadStart = HI_FALSE;
        pthread_join(gs_VencPid, 0);
    }
    printf("Venc thread Exit.\n");
    return HI_SUCCESS;
}

HI_S32 VENC_Start(VENC_CHN VencChn, PAYLOAD_TYPE_E enType, PIC_SIZE_E enSize, SAMPLE_RC_E enRcMode,
    HI_U32 u32Profile, HI_BOOL bRcnRefShareBuf, VENC_GOP_ATTR_S *pstGopAttr)
{
    HI_S32 s32Ret;
    VENC_RECV_PIC_PARAM_S stRecvParam;

    s32Ret = VENC_Create(VencChn, enType, enSize, enRcMode, u32Profile, bRcnRefShareBuf, pstGopAttr);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("SAMPLE_COMM_VENC_Create failed with%#x! \n", s32Ret);
        return HI_FAILURE;
    }
    
    stRecvParam.s32RecvPicNum = -1;
    s32Ret = HI_MPI_VENC_StartRecvFrame(VencChn, &stRecvParam);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("HI_MPI_VENC_StartRecvPic failed with%#x! \n", s32Ret);
        return HI_FAILURE;
    }
    return HI_SUCCESS;
}


int Car_main(void)
{
    /* 视频相关 */
    HI_S32 i;
    HI_S32 s32Ret;
    SIZE_S          stSize[3];
    PIC_SIZE_E      enSize[3]       = {PIC_2592x1536, PIC_D1_MIPI, PIC_1080P};//cao!!! 通道0分辨率只能是PIC_2592x1536
    HI_S32          s32ChnNum       = 1;//有效编码通道数量
    VENC_CHN        VencChn[2]      = {1,2};
    HI_U32          u32Profile[2]   = {0,0};
    PAYLOAD_TYPE_E  enPayLoad[2]    = {PT_H265, PT_H264};
    VENC_GOP_MODE_E enGopMode       = VENC_GOPMODE_NORMALP;
    SAMPLE_RC_E     enRcMode        = SAMPLE_RC_CBR;
    HI_BOOL         bRcnRefShareBuf = HI_TRUE;
    VI_DEV          ViDev           = 0;
    VI_PIPE         ViPipe          = 0;
    VI_CHN          ViChn           = 0;
    VPSS_GRP        VpssGrp         = 0;
    VPSS_CHN        VpssChn[2]      = {1,2};
    SAMPLE_VI_CONFIG_S stViConfig;
    VENC_GOP_ATTR_S stGopAttr;
    HI_BOOL         abChnEnable[VPSS_MAX_PHY_CHN_NUM] = {0,1,1};//关闭通道0 开启通道1 通道2
    VPSS_LOW_DELAY_INFO_S  stLowDelayInfo;
    HI_U32 u32SupplementConfig = HI_FALSE;

/*尝试先弄音频*/
    // VB_CONFIG_S stVbConf;
    // s32Ret = memset_s(&stVbConf, sizeof(VB_CONFIG_S), 0, sizeof(VB_CONFIG_S));
    // if (s32Ret != EOK) {
    //     printf("%s: memset_s failed, ret:0x%x.\n", __FUNCTION__, s32Ret);
    //     return s32Ret;
    // }

    // s32Ret = SAMPLE_COMM_SYS_Init(&stVbConf);
    // if (s32Ret != HI_SUCCESS) {
    //     printf("%s: system init failed with %d!\n", __FUNCTION__, s32Ret);
    //     return HI_FAILURE;
    // }
    // Audio_Init();
    // AUDIO_AiAenc(); // 所有音频相关初始化并开启音频编码线程
/*尝试先弄音频*/

    for(i = 0; i < 3; i++)
    {
        s32Ret = SAMPLE_COMM_SYS_GetPicSize(enSize[i], &stSize[i]);
        if (HI_SUCCESS != s32Ret)
        {
            EPT("SAMPLE_COMM_SYS_GetPicSize failed!\n");
            return s32Ret;
        }
    }
    SAMPLE_COMM_VI_GetSensorInfo(&stViConfig);
    if(SAMPLE_SNS_TYPE_BUTT == stViConfig.astViInfo[0].stSnsInfo.enSnsType)
    {
        EPT("Not set SENSOR%d_TYPE !\n",0);
        return HI_FAILURE;
    }
    s32Ret = VENC_CheckSensor(stViConfig.astViInfo[0].stSnsInfo.enSnsType,stSize[0]);
    if(s32Ret != HI_SUCCESS)//如果通道0的分辨率超过了Sensor的最大分辨率,则会重置为Sensor的最大分辨率
    {
        s32Ret = VENC_ModifyResolution(stViConfig.astViInfo[0].stSnsInfo.enSnsType,&enSize[0],&stSize[0]);
        if(s32Ret != HI_SUCCESS)
        {
            return HI_FAILURE;
        }
    }

    s32Ret = VENC_VI_Init(&stViConfig, HI_FALSE,u32SupplementConfig);//在这里面配置mipi初始化
    if(s32Ret != HI_SUCCESS)
    {
        EPT("Init VI err for %#x!\n", s32Ret);
        return HI_FAILURE;
    }

    s32Ret = VENC_VPSS_Init(VpssGrp,abChnEnable,DYNAMIC_RANGE_SDR8,PIXEL_FORMAT_YVU_SEMIPLANAR_420,stSize,stViConfig.astViInfo[0].stSnsInfo.enSnsType);
    if (HI_SUCCESS != s32Ret)
    {
        EPT("Init VPSS err for %#x!\n", s32Ret);
        goto EXIT_VI_STOP;
    }

    /*设置某个通道低延迟(只能有一个通道低延迟,若开启了AI,则不能开低延迟)*/
    // stLowDelayInfo.bEnable = HI_TRUE;
    // stLowDelayInfo.u32LineCnt = stSize[2].u32Height/2;
    // s32Ret = HI_MPI_VPSS_SetLowDelayAttr(VpssGrp,VpssChn[1],&stLowDelayInfo);
    // if(s32Ret != HI_SUCCESS)
    // {
    //     EPT("Set LowDelay Attr for %#x!\n", s32Ret);
    //     goto EXIT_VPSS_STOP;
    // }

    s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, ViChn, VpssGrp);
    if(s32Ret != HI_SUCCESS)
    {
        EPT("VI Bind VPSS err for %#x!\n", s32Ret);
        goto EXIT_VPSS_STOP;
    }

    /*配置VO参数*/
    g_lcdMediaInfo.vpssGrp = 0;
    g_lcdMediaInfo.vpssChn0 = VpssChn[0];
    StVoParamCfg(&g_lcdMediaInfo.voCfg);
    SAMPLE_PRT("配置VO参数\n");
    /*启动VO到MIPI lcd通路*/
    s32Ret = SampleCommVoStartMipi(&g_lcdMediaInfo.voCfg);
    if(s32Ret != HI_SUCCESS)
    {
        EPT("start vo FAIL. s32Ret: 0x%x\n", s32Ret);
        // goto EXIT_STOP_VO;
        goto EXIT_VPSS_STOP;
    }
    /*VPSS绑定VO*/
    s32Ret = SAMPLE_COMM_VPSS_Bind_VO(0,VpssChn[0],0,0);
    if(s32Ret != HI_SUCCESS)
    {
        EPT("vo bind vpss FAIL. s32Ret: 0x%x\n", s32Ret);
        goto EXIT_STOP_VO;
    }
    
    /* 创建工作线程运行ai */
    gs_aiPara.VpssGrp = VpssGrp;
    gs_aiPara.VpssChn = VpssChn[1];
    gs_aiPara.VencChn = VencChn[0];
    s32Ret = pthread_create(&g_aiProcessThread, NULL, Yolo_GetVpssChnFrame, (HI_VOID*)&gs_aiPara);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("ai proccess thread creat fail:%s\n", strerror(s32Ret));
        goto EXIT_VENC_H264_STOP;
    }

    /*start stream venc*/
    s32Ret = COMM_VENC_GetGopAttr(enGopMode,&stGopAttr);
    if (HI_SUCCESS != s32Ret)
    {
        EPT("Venc Get GopAttr for %#x!\n", s32Ret);
        goto EXIT_VI_VPSS_UNBIND;
    }
    /***encode h.264 **/
    s32Ret = VENC_Start(VencChn[0], enPayLoad[1], enSize[2], enRcMode,u32Profile[0],bRcnRefShareBuf,&stGopAttr);//第一个参数是VENC通道1
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("Venc Start failed for %#x!\n", s32Ret);
        goto EXIT_VI_VPSS_UNBIND;
    }
    /* 若开启了AI,则VPSS和VENC不能绑定 */
    // s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(VpssGrp, VpssChn[1], VencChn[0]);//最后一个参数是VENC通道1
    // if (HI_SUCCESS != s32Ret)
    // {
    //     SAMPLE_PRT("Venc bind Vpss failed for %#x!\n", s32Ret);
    //     goto EXIT_VENC_H264_STOP;
    // }

    SAMPLE_PRT("VENC_Create chn[%d] success\n",VencChn[0]);

    s32Ret = VENC_StartGetStream(VencChn,s32ChnNum);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("Start Venc failed!\n");
        goto EXIT_VENC_H264_UnBind;
    }
#ifdef AUDIO_SEND_ON
    Audio_Init();
    AUDIO_AiAenc(); // 所有音频相关初始化并开启音频编码线程
    AUDIO_AdecAo(); 
#endif
    

    pthread_mutex_lock(&g_exit_mutex); // 上锁
    while (!g_Quit) {
        // 这个调用会：
        //   1) 自动释放 g_exit_mutex
        //   2) 当前线程挂起（不占 CPU）
        //   3) 直到收到 pthread_cond_signal / broadcast 唤醒
        //   4) 重新获得 exit_mutex，然后返回
        pthread_cond_wait(&g_exit_cond, &g_exit_mutex);
    }
    pthread_mutex_unlock(&g_exit_mutex); // 解锁

    /*exit process*/
    VENC_StopGetStream();// 停止VENC线程
    SAMPLE_VO_DISABLE_MIPITx(g_lcdMediaInfo.mipi_fd);
    SampleCloseMipiTxFd(g_lcdMediaInfo.mipi_fd);
    system("echo 0 > /sys/class/gpio/gpio55/value");//关闭液晶屏背光
#ifdef AUDIO_SEND_ON
    clear_Audio_Resource(1,SAMPLE_AUDIO_INNER_AI_DEV,1);
#endif

EXIT_VENC_H264_UnBind:
    SAMPLE_COMM_VPSS_UnBind_VENC(VpssGrp,VpssChn[1],VencChn[0]);
EXIT_VENC_H264_STOP:
    SAMPLE_COMM_VENC_Stop(VencChn[0]);
EXIT_STOP_VO:
    SAMPLE_COMM_VO_StopVO(&g_lcdMediaInfo.voCfg);
EXIT_VI_VPSS_UNBIND:
    SAMPLE_COMM_VI_UnBind_VPSS(ViPipe,ViChn,VpssGrp);
EXIT_VPSS_STOP:
    SAMPLE_COMM_VPSS_Stop(VpssGrp,abChnEnable);
EXIT_VI_STOP:
    SAMPLE_COMM_VI_StopVi(&stViConfig);
    SAMPLE_COMM_SYS_Exit();

    return s32Ret;
}




#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */