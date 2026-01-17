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
#include "CarButton.h"
#include "app_callbacks.h"
#include "CarAudio.h"
#include <semaphore.h>
#include <sys/wait.h>
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

FILE *g_pAudioPipe = NULL;
pid_t g_ffmpeg_pid = -1;
#define AUDIO_MICIN_GAIN_OPEN 0 /* should be 1 when micin */
#define GET_STREAM_ERRNOR_NUM  (0xa017800e)
#define USLEEP_20000 (20000)
extern RTSP_PushClient* g_rtsp_pc; // 全局推流管理
extern rtsp_session_c*  g_rtsp_ss; // 全局推流会话管理

static PAYLOAD_TYPE_E gs_enPayloadType = PT_AAC;
static HI_BOOL gs_bAioReSample = HI_FALSE;
// static HI_BOOL gs_bAioReSample = HI_TRUE;
static HI_BOOL gs_bUserGetMode = HI_FALSE;
static HI_BOOL gs_bAoVolumeCtrl = HI_FALSE;
static AUDIO_SAMPLE_RATE_E g_in_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
static AUDIO_SAMPLE_RATE_E g_out_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
/* 0: close, 1: record, 2:reserved, 3:talkv2 */
static HI_U32 g_ai_vqe_type = 1;
static HI_BOOL g_sample_audio_exit = HI_FALSE;

static AI_RECORDVQE_CONFIG_S g_ai_record_vqe_attr;
static AI_TALKVQEV2_CONFIG_S g_ai_talkv2_vqe_attr;


/**
 * 创建音频专用命名管道
 * @return 0成功，-1失败
 */
int create_audio_pipe() {
    // 检查管道是否已存在
    if (access(AUDIO_PIPE_PATH, F_OK) == 0) {
        // 尝试移除现有管道
        if (unlink(AUDIO_PIPE_PATH) != 0) {
            perror("无法删除现有管道");
            return -1;
        }
    }

    // 创建新管道
    if (mkfifo(AUDIO_PIPE_PATH, PIPE_PERMISSIONS) != 0) {
        perror("管道创建失败");
        return -1;
    }

    // 设置管道缓冲区大小 (需要root权限)
    int fd = open(AUDIO_PIPE_PATH, O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        perror("无法打开管道设置缓冲区");
        return -1;
    }
    
    // 尝试设置缓冲区大小
    if (fcntl(fd, F_SETPIPE_SZ, PIPE_BUFFER_SIZE) < 0) {
        printf(stderr, "警告: 无法设置管道缓冲区大小(需要root权限), 使用默认值\n");
        // 非致命错误，继续执行
    }
    
    close(fd);
    return 0;
}

/**
 * 安全销毁命名管道
 */
void destroy_audio_pipe() {
    // 确保管道存在
    if (access(AUDIO_PIPE_PATH, F_OK) != 0) {
        return; // 管道不存在
    }

    // 检查是否有进程在使用管道
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "lsof %s > /dev/null 2>&1", AUDIO_PIPE_PATH);
    
    if (system(cmd) == 0) {
        fprintf(stderr, "警告: 管道 %s 正在使用中，延迟删除\n", AUDIO_PIPE_PATH);
        
        // 尝试强制关闭使用者
        snprintf(cmd, sizeof(cmd), "fuser -k %s > /dev/null 2>&1", AUDIO_PIPE_PATH);
        system(cmd);
        
        usleep(500000); // 等待500ms
    }

    // 删除管道文件
    if (unlink(AUDIO_PIPE_PATH) != 0) {
        perror("管道删除失败");
    }
}


/**
 * 初始化音频管道系统
 * 程序启动时调用
 * 程序退出时自动销毁音频管道
 */
void audio_pipe_init()
{
    destroy_audio_pipe(); // 清理旧管道
    if (create_audio_pipe() != 0) {
        printf(stderr, "严重错误: 无法创建音频管道\n");
        exit(EXIT_FAILURE);
    }
    
    // 设置程序退出时的自动清理
    // atexit(destroy_audio_pipe);
}


/**
 * 启动FFmpeg拉流进程
 * @return 成功返回子进程PID，失败返回-1
 */
pid_t start_ffmpeg_stream() {
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork failed");
        return -1;
    }
    
    if (pid == 0) { // 子进程
        // 关闭所有打开的文件描述符（除了标准流）
        for (int i = sysconf(_SC_OPEN_MAX); i >= 3; i--) {
            close(i);
        }
        
        // 执行FFmpeg命令
        execl("/bin/sh", "sh", "-c", FFMPEG_CMD, (char *)NULL);
        
        // 如果执行到这里说明execl失败
        perror("execl failed");
        _exit(1);
    }
    
    return pid;
}

/**
 * 停止FFmpeg拉流进程
 */
void stop_ffmpeg_stream(pid_t pid) {
    if (pid > 0) {
        // 发送SIGTERM信号
        kill(pid, SIGTERM);
        
        // 等待进程退出
        int status;
        waitpid(pid, &status, 0);
        
        // 检查是否正常退出
        if (WIFSIGNALED(status)) {
            printf("FFmpeg terminated by signal: %d\n", WTERMSIG(status));
        }
    }
}




/* function : Add dynamic load path */
#ifndef HI_VQE_USE_STATIC_MODULE_REGISTER
HI_VOID SAMPLE_AUDIO_AddLibPath(HI_VOID)
{
    HI_S32 s32Ret;
    HI_CHAR aszLibPath[FILE_NAME_LEN] = {0};
#if defined(__HuaweiLite__) && (!defined(__OHOS__))
    s32Ret = snprintf_s(aszLibPath, FILE_NAME_LEN, FILE_NAME_LEN - 1, "/sharefs/");
    if (s32Ret <= EOK) {
        printf("\n snprintf_s fail! ret = 0x%x", s32Ret);
        return;
    }
#else
#endif
    s32Ret = Audio_Dlpath(aszLibPath);
    if (s32Ret != HI_SUCCESS) {
        printf("%s: add lib path %s failed\n", __FUNCTION__, aszLibPath);
    }
    return;
}
#endif

static hi_void sample_audio_adec_ao_init_param(AIO_ATTR_S *attr)
{
    attr->enSamplerate = AUDIO_SAMPLE_RATE_48000;
    attr->u32FrmNum = FPS_30;
    attr->enBitwidth = AUDIO_BIT_WIDTH_16;
    attr->enWorkmode = AIO_MODE_I2S_MASTER;
    attr->enSoundmode = AUDIO_SOUND_MODE_MONO; // AUDIO_SOUND_MODE_STEREO;
    attr->u32ChnCnt = 1; /* 2: chn num */
    attr->u32ClkSel = 1;
    attr->enI2sType = AIO_I2STYPE_INNERCODEC;
    attr->u32PtNumPerFrm = AACLC_SAMPLES_PER_FRAME;
    attr->u32EXFlag = 0;

    gs_bAioReSample = HI_FALSE;
    g_in_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
    g_out_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
}

static hi_void sample_audio_ai_aenc_init_param(AIO_ATTR_S *attr)
{
    attr->enSamplerate = AUDIO_SAMPLE_RATE_48000; // AUDIO_SAMPLE_RATE_44100
    attr->enBitwidth = AUDIO_BIT_WIDTH_16;
    attr->enWorkmode = AIO_MODE_I2S_MASTER;
    attr->enSoundmode = AUDIO_SOUND_MODE_MONO; // AUDIO_SOUND_MODE_STEREO;
    attr->u32EXFlag = 0;
    attr->u32FrmNum = FPS_30;
    attr->u32ChnCnt = 1; // 2; /* 2: chn num */
    attr->u32ClkSel = 1;
    attr->enI2sType = AIO_I2STYPE_INNERCODEC;
    attr->u32PtNumPerFrm = AACLC_SAMPLES_PER_FRAME;

    gs_bAioReSample = HI_FALSE;
    g_in_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
    g_out_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
}

static HI_S32 SAMPLE_AUDIO_Getchar(HI_VOID)
{
    int c;

    if (g_sample_audio_exit == HI_TRUE) {
        SAMPLE_COMM_AUDIO_DestroyAllTrd();
        SAMPLE_COMM_SYS_Exit();
        printf("\033[0;31mprogram exit abnormally!\033[0;39m\n");
        return -1;
    }

    c = getchar();

    if (g_sample_audio_exit == HI_TRUE) {
        SAMPLE_COMM_AUDIO_DestroyAllTrd();
        SAMPLE_COMM_SYS_Exit();
        printf("\033[0;31mprogram exit abnormally!\033[0;39m\n");
        return -1;
    }

    return c;
}

/* function : PT Number to String */
static char *AUDIO_Pt2Str(PAYLOAD_TYPE_E enType)
{
    if (enType == PT_G711A) {
        return "g711a";
    } else if (enType == PT_G711U) {
        return "g711u";
    } else if (enType == PT_ADPCMA) {
        return "adpcm";
    } else if (enType == PT_G726) {
        return "g726";
    } else if (enType == PT_LPCM) {
        return "pcm";
    } else if (enType == PT_AAC) {
        return "aac";
    } else if (enType == PT_MP3) {
        return "mp3";
    } else {
        return "data";
    }
}

static FILE *AUDIO_OpenAencFile(AENC_CHN AeChn, PAYLOAD_TYPE_E enType)
{
    FILE *pfd = NULL;
    HI_CHAR aszFileName[FILE_NAME_LEN] = {0};
    HI_S32 s32Ret;
    /* create file for save stream */
#if defined(__HuaweiLite__) && (!defined(__OHOS__))
    s32Ret = snprintf_s(aszFileName, FILE_NAME_LEN, FILE_NAME_LEN - 1, "/sharefs/audio_chn%d.%s", AeChn,
        AUDIO_Pt2Str(enType));
    if (s32Ret <= EOK) {
        printf("\n snprintf_s fail! ret = 0x%x", s32Ret);
        return NULL;
    }
#else
    s32Ret = snprintf_s(aszFileName, FILE_NAME_LEN, FILE_NAME_LEN - 1,
        "0705audio_chn%d.%s", AeChn, AUDIO_Pt2Str(enType));
    if (s32Ret <= EOK) {
        printf("\n snprintf_s fail! ret = 0x%x", s32Ret);
        return NULL;
    }
#endif
    pfd = fopen(aszFileName, "w+");
    if (pfd == NULL) {
        printf("%s: open file %s failed\n", __FUNCTION__, aszFileName);
        return NULL;
    }
    printf("open stream file:\"%s\" for aenc ok\n", aszFileName);
    return pfd;
}

static void *AUDIO_AencProc(void *parg)
{
    HI_S32 s32Ret;
    AUDIO_STREAM_S stStream;
    struct timeval TimeoutVal;
    FILE *pfd = AUDIO_OpenAencFile(0, gs_enPayloadType);
    while (!g_Quit)
    {
        while (g_audio_send == 0) {
            // 使用信号量等待而不是忙等待
            sem_wait(&g_audio_sem);
            if (g_Quit) 
                break;
        }
        if (g_Quit) break; // 再次检查退出条件

        TimeoutVal.tv_sec = 1;
        TimeoutVal.tv_usec = 0;
        static HI_S32 cnt = 0;
        
        s32Ret = HI_MPI_AENC_GetStream(0, &stStream, HI_FALSE);
        if (s32Ret == GET_STREAM_ERRNOR_NUM) {
            // printf("音频编码通道缓存为空\n");
            usleep(USLEEP_20000);
            continue;
        }
        if (HI_SUCCESS != s32Ret) {
            // printf("没有音频包,s32Ret = %d\n",s32Ret);
            break;
        }
        
        /* save audio stream to file */
        /* 摄像头作为客户端 */
        // (HI_VOID)fwrite(stStream.pStream, 1, stStream.u32Len, pfd);
        // (HI_VOID)fflush(pfd);

        if(g_rtsp_pc != NULL){
            // printf("有音频包,准备发送\n");
            rtsp_client_tx_audio(g_rtsp_pc,g_rtsp_ss,stStream.pStream,stStream.u32Len,stStream.u64TimeStamp);
        }

        /*release the stream */
        s32Ret = HI_MPI_AENC_ReleaseStream(0, &stStream);
        if (HI_SUCCESS != s32Ret ) {
            printf("%s: HI_MPI_AENC_ReleaseStream(%d), failed with %#x!\n", \
                __FUNCTION__, 0, s32Ret);
            break;
        }
    }

    // 关闭文件
    if (pfd) {
        fclose(pfd);
        pfd = NULL;
    }

    return NULL;
}



/* 尝试用FFmpeg向外推流的方式 */
// static void *AUDIO_AencProc(void *parg)
// {
//     HI_S32 s32Ret;
//     AUDIO_STREAM_S stStream;
//     FILE *pfd = AUDIO_OpenAencFile(0, gs_enPayloadType);
    
//     // FFmpeg 管道和进程状态
//     int ffmpeg_pipe[2] = {-1, -1};
//     pid_t ffmpeg_pid = -1;
//     int ffmpeg_running = 0;
    
//     // 复用已有的 RTSP 会话参数
//     char rtp_target[128] = {0};
//     snprintf(rtp_target, sizeof(rtp_target), "rtp://192.140.166.104:%d", g_audioSend_Port);
//     const char *audio_format = "aac";  // 编码格式
//     int sample_rate = 48000;           // 采样率
//     int channels = 1;                  // 声道数
//     // 将数字参数转换为字符串
//     char sample_rate_str[16] = {0};
//     char channels_str[16] = {0};
//     snprintf(sample_rate_str, sizeof(sample_rate_str), "%d", sample_rate);
//     snprintf(channels_str, sizeof(channels_str), "%d", channels);

//     // 动态构建 FFmpeg 命令
//     char ffmpeg_cmd[256] = {0};

//     while (!g_Quit)
//     {
//         // 等待音频发送信号
//         while (g_audio_send == 0) {
//             // 如果FFmpeg正在运行，先停止它
//             if (ffmpeg_running) {
//                 close(ffmpeg_pipe[1]); // 关闭写端会触发FFmpeg退出
//                 waitpid(ffmpeg_pid, NULL, 0); // 等待FFmpeg退出
//                 ffmpeg_running = 0;
//                 ffmpeg_pid = -1;
//                 ffmpeg_pipe[0] = ffmpeg_pipe[1] = -1;
//             }
            
//             sem_wait(&g_audio_sem);
//             if (g_Quit) 
//                 break;
//         }
//         if (g_Quit) break;

//         // 当需要发送音频但FFmpeg未运行时，启动FFmpeg
//         if (!ffmpeg_running && g_audio_send == 1) {
//             // 创建管道
//             if (pipe(ffmpeg_pipe)) {
//                 perror("创建管道失败");
//                 continue;
//             }
//             fcntl(ffmpeg_pipe[1], F_SETFL, O_NONBLOCK); // 非阻塞写入

//             // 构建完整的 FFmpeg 命令字符串
//             snprintf(ffmpeg_cmd, sizeof(ffmpeg_cmd),
//                      // "ffmpeg -re -f aac -i pipe:0 -ar 48000 -ac 1 -c:a copy -f rtp rtp://192.140.166.104:%d",
//                      "ffmpeg -re -f aac -i pipe:0 -ar 48000 -ac 1 -c:a copy -f rtp_mpegts  rtp://192.140.166.104:%d",
//                      g_audioSend_Port);
//             printf("启动FFmpeg命令: %s\n", ffmpeg_cmd);

//             // 构建复用现有会话的 FFmpeg 命令
//             pid_t pid = fork();
//             if (pid == 0) {
//                 // 子进程：FFmpeg
//                 close(ffmpeg_pipe[1]); // 关闭写端
                
//                 // 重定向管道到标准输入
//                 dup2(ffmpeg_pipe[0], STDIN_FILENO);
//                 close(ffmpeg_pipe[0]);

//                 // 使用 shell 执行命令
//                 execl("/bin/sh", "sh", "-c", ffmpeg_cmd, (char *)NULL);
//             } 
//             else if (pid > 0) {
//                 // 父进程
//                 ffmpeg_pid = pid;
//                 ffmpeg_running = 1;
//                 close(ffmpeg_pipe[0]); // 关闭读端
                
//                 printf("启动FFmpeg音频推流，复用现有会话\n");
//             } 
//             else {
//                 perror("fork FFmpeg 失败");
//                 close(ffmpeg_pipe[0]);
//                 close(ffmpeg_pipe[1]);
//                 ffmpeg_pipe[0] = ffmpeg_pipe[1] = -1;
//             }
//         }

//         // 获取音频流
//         s32Ret = HI_MPI_AENC_GetStream(0, &stStream, HI_FALSE);
//         if (s32Ret == GET_STREAM_ERRNOR_NUM) {
//             usleep(USLEEP_20000);
//             continue;
//         }
//         if (HI_SUCCESS != s32Ret) {
//             // 错误处理
//             printf("获取音频流失败: %#x\n", s32Ret);
//             break;
//         }
        
//         // 当FFmpeg正在运行时，发送音频数据
//         if (ffmpeg_running && g_audio_send == 1) {
//             ssize_t written = write(ffmpeg_pipe[1], stStream.pStream, stStream.u32Len);
            
//             // 调试信息
//             static int packet_count = 0;
//             if ((packet_count++ % 50) == 0) {
//                 printf("发送音频包: 大小=%u, 时间戳=%llu\n", 
//                        stStream.u32Len, stStream.u64TimeStamp);
//             }
            
//             if (written < 0) {
//                 if (errno != EAGAIN && errno != EWOULDBLOCK) {
//                     perror("写入 FFmpeg 管道失败");
//                     // 发生严重错误，停止FFmpeg
//                     close(ffmpeg_pipe[1]);
//                     waitpid(ffmpeg_pid, NULL, 0);
//                     ffmpeg_running = 0;
//                     ffmpeg_pid = -1;
//                     ffmpeg_pipe[0] = ffmpeg_pipe[1] = -1;
//                 }
//             }
//         }

//         // 释放音频流
//         s32Ret = HI_MPI_AENC_ReleaseStream(0, &stStream);
//         if (HI_SUCCESS != s32Ret) {
//             printf("%s: HI_MPI_AENC_ReleaseStream failed with %#x\n", __FUNCTION__, s32Ret);
//             break;
//         }
//     }

//     // 清理资源
//     if (ffmpeg_running) {
//         close(ffmpeg_pipe[1]); // 关闭管道会触发FFmpeg退出
//         waitpid(ffmpeg_pid, NULL, 0);
//         printf("停止FFmpeg音频推流\n");
//     }
    
//     if (pfd) {
//         fclose(pfd);
//     }

//     return NULL;
// }



static HI_VOID AUDIO_AiAencInner(AUDIO_DEV AiDev, AUDIO_DEV AoDev, HI_S32 s32AencChnCnt, AIO_ATTR_S *pstAioAttr)
{
    HI_S32 i, j, s32Ret;
    AI_CHN AiChn;
    AENC_CHN AeChn = 0;
    HI_BOOL bSendAdec = HI_TRUE;
    pthread_t AencPid;

    for (i = 0; i < s32AencChnCnt; i++) {
        AeChn = i;
        AiChn = i;

        if (gs_bUserGetMode == HI_TRUE) {
            s32Ret = SAMPLE_COMM_AUDIO_CreateTrdAiAenc(AiDev, AiChn, AeChn);
        } 
        else {
            s32Ret = SAMPLE_COMM_AUDIO_AencBindAi(AiDev, AiChn, AeChn);
        }
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_DBG(s32Ret);
            goto EXIT;
        }
        printf("Ai(AiDev=%d,AiChn=%d) bind to AencChn:%d ok!\n", AiDev, AiChn, AeChn);
    }

    s32Ret = pthread_create(&AencPid, 0, AUDIO_AencProc, NULL);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        goto EXIT;
    }
    printf("音频编码线程创建成功\n");
    return;

EXIT:
    for (j = 0; j < i; j++) {
        if (gs_bUserGetMode == HI_TRUE) {
            SAMPLE_COMM_AUDIO_DestroyTrdAi(AiDev, j);
        } else {
            SAMPLE_COMM_AUDIO_AencUnbindAi(AiDev, j, j);
        }
    }
    return;
}

HI_S32 clear_Audio_Resource(HI_S32 s32AencChnCnt,AUDIO_DEV AiDev,HI_S32 s32AiChnCnt)
{
    HI_S32 s32Ret;
    AI_CHN AiChn;
    AENC_CHN AeChn = 0;

    for (int i = 0; i < s32AencChnCnt; i++) {
        AeChn = i;
        AiChn = i;

        if (gs_bUserGetMode == HI_TRUE) 
            s32Ret = SAMPLE_COMM_AUDIO_DestroyTrdAi(AiDev, AiChn);
        else 
            s32Ret = SAMPLE_COMM_AUDIO_AencUnbindAi(AiDev, AiChn, AeChn);
        if (s32Ret != HI_SUCCESS)
            SAMPLE_DBG(s32Ret);
    }

    s32Ret = SAMPLE_COMM_AUDIO_StopAenc(s32AencChnCnt);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }

    s32Ret = SAMPLE_COMM_AUDIO_StopAi(AiDev, s32AiChnCnt, gs_bAioReSample, HI_FALSE);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }

/* 音频解码部分的资源处理 */
    s32Ret = SAMPLE_COMM_AUDIO_AoUnbindAdec(0, 0, 0);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }
	
    s32Ret = SAMPLE_COMM_AUDIO_StopAo(0, 1, gs_bAioReSample);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }

    s32Ret = SAMPLE_COMM_AUDIO_StopAdec(0);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }

    return s32Ret;
}

HI_S32 AUDIO_AiAenc(HI_VOID)
{
    HI_S32 s32Ret;
    HI_S32 s32AiChnCnt;
    HI_S32 s32AencChnCnt;
    AIO_ATTR_S stAioAttr;
    AUDIO_DEV AiDev = SAMPLE_AUDIO_INNER_AI_DEV;
    AUDIO_DEV AoDev = SAMPLE_AUDIO_INNER_AO_DEV;
    // 1. 初始化音频参数
    sample_audio_ai_aenc_init_param(&stAioAttr);
    // 2. 启动音频输入设备(AI)
    s32AiChnCnt = stAioAttr.u32ChnCnt; // 1个通道
    s32Ret = SAMPLE_COMM_AUDIO_StartAi(AiDev, s32AiChnCnt, &stAioAttr, g_out_sample_rate, gs_bAioReSample, NULL, 0);
    // s32Ret = SAMPLE_COMM_AUDIO_StartAi(AiDev, s32AiChnCnt, &stAioAttr, g_out_sample_rate, gs_bAioReSample, NULL, 2);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        goto EXIT;
    }
    // 3. 配置音频编解码器
    s32Ret = SAMPLE_COMM_AUDIO_CfgAcodec(&stAioAttr);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        goto STOP_AI;
    }
    // 4. 启动音频编码器(AENC)
    s32AencChnCnt = stAioAttr.u32ChnCnt >> (HI_U32)stAioAttr.enSoundmode;
    s32Ret = SAMPLE_COMM_AUDIO_StartAenc(s32AencChnCnt, &stAioAttr, gs_enPayloadType);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        goto STOP_AI;
    }
    // 5. 绑定AI和AENC通道,开启线程进行音频处理
    AUDIO_AiAencInner(AiDev, AoDev, s32AencChnCnt, &stAioAttr);
    // 6. 清理资源
    // clear_Audio_Resource(s32AencChnCnt,AiDev,s32AiChnCnt);
    return s32Ret;
STOP_AI:
    s32Ret = SAMPLE_COMM_AUDIO_StopAi(AiDev, s32AiChnCnt, gs_bAioReSample, HI_FALSE);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }
EXIT:
    return s32Ret;
}

/* function : get stream from file, and send it to Adec */
// static void *AUDIO_AdecProc(void *parg)
// {
//     HI_S32 s32Ret;
//     AUDIO_STREAM_S stAudioStream;
//     const HI_U32 u32Len = 640;
//     HI_U32 u32ReadLen;
//     HI_S32 s32AdecChn = 0;
//     HI_U8 *pu8AudioStream = NULL;
//     // FILE *pfd = "test.aac";  //普通文件
//     FILE *pfd = AUDIO_PIPE_PATH;
//     HI_BOOL bIsPipe = HI_FALSE; // 是管道文件
//     struct stat stFileInfo;
//     int last_audio_recv = -1;  // 记录上次状态

//     pu8AudioStream = (HI_U8 *)malloc(sizeof(HI_U8) * MAX_AUDIO_STREAM_LEN);
//     if (pu8AudioStream == NULL) {
//         printf("%s: malloc failed!\n", __FUNCTION__);
//         return NULL;
//     }
//     // if (fstat(fileno(pfd), &stFileInfo) == 0) {
//     //     if (S_ISFIFO(stFileInfo.st_mode)) {
//     //         bIsPipe = HI_TRUE;
//     //         printf("%s: Opened FIFO pipe\n", __FUNCTION__);
            
//     //         struct timeval tv = {
//     //             .tv_sec = 1,
//     //             .tv_usec = 0
//     //         };
//     //         setsockopt(fileno(pfd), SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
//     //         setvbuf(pfd, NULL, _IOFBF, 65536);
//     //     }
//     // }

//     while(!g_Quit)
//     {
//         while (g_audio_recv == 0) {
//             // 使用信号量等待而不是忙等待
//             sem_wait(&g_audioRecv_sem);
//             if (g_Quit) 
//                 break;
//         }
//         if (g_Quit) break; // 再次检查退出条件


//         /* read from file */
//         stAudioStream.pStream = pu8AudioStream;
//         u32ReadLen = fread(stAudioStream.pStream, 1, u32Len, pfd);

//         if (u32ReadLen <= 0) {
//             if (bIsPipe) {
//                 if (feof(pfd)) {
//                     printf("%s: Pipe EOF reached\n", __FUNCTION__);
//                     s32Ret = HI_MPI_ADEC_SendEndOfStream(s32AdecChn, HI_FALSE);
//                     if (s32Ret != HI_SUCCESS) {
//                         printf("%s: HI_MPI_ADEC_SendEndOfStream failed!\n", __FUNCTION__);
//                     }
//                 } 
//                 else if (ferror(pfd) && (errno == EAGAIN || errno == EWOULDBLOCK)) {
//                     clearerr(pfd);
//                     usleep(10000);
//                     continue;
//                 } 
//                 else {
//                     printf("%s: Pipe read error: %s\n", __FUNCTION__, strerror(errno));
//                     break;
//                 }
//             } 
//             else {
//                 s32Ret = HI_MPI_ADEC_SendEndOfStream(s32AdecChn, HI_FALSE);
//                 if (s32Ret != HI_SUCCESS) {
//                     printf("%s: HI_MPI_ADEC_SendEndOfStream failed!\n", __FUNCTION__);
//                 }
//                 fseek(pfd, 0, SEEK_SET);
//                 continue;
//             }
//         }


//         /* here only demo adec streaming sending mode, but pack sending mode is commended */
//         stAudioStream.u32Len = u32ReadLen;
//         s32Ret = HI_MPI_ADEC_SendStream(s32AdecChn, &stAudioStream, HI_TRUE);
//         if (s32Ret != HI_SUCCESS) {
//             printf("%s: HI_MPI_ADEC_SendStream(%d) failed with %#x!\n", __FUNCTION__, s32AdecChn, s32Ret);
//             break;
//         }
//     }


//     free(pu8AudioStream);
//     pu8AudioStream = HI_NULL;
//     if (pfd != NULL) {
//         fclose(pfd);
//     }

//     return NULL;
// }

static void *AUDIO_AdecProc(void *parg)
{
    HI_S32 s32Ret;
    AUDIO_STREAM_S stAudioStream;
    const HI_U32 u32Len = 640;
    HI_U32 u32ReadLen;
    HI_S32 s32AdecChn = 0;
    HI_U8 *pu8AudioStream = NULL;
    HI_BOOL bIsPipe = HI_FALSE;
    struct stat stFileInfo;
    int last_audio_recv = -1;  // 记录上次状态

    pu8AudioStream = (HI_U8 *)malloc(sizeof(HI_U8) * MAX_AUDIO_STREAM_LEN);
    if (pu8AudioStream == NULL) {
        printf("%s: malloc failed!\n", __FUNCTION__);
        return NULL;
    }

    while(!g_Quit)
    {
        // 检查音频接收状态是否变化
        if (last_audio_recv != g_audio_recv) {
            if (g_audio_recv) {
                printf("%s: Audio receive enabled\n", __FUNCTION__);
                
                // 确保管道存在
                if (access(AUDIO_PIPE_PATH, F_OK) != 0) {
                    if (create_audio_pipe() != 0) {
                        printf("%s: Failed to create audio pipe\n", __FUNCTION__);
                        g_audio_recv = 0;
                        last_audio_recv = g_audio_recv;
                        continue;
                    }
                }
                printf("管道存在\n");
                // 启动FFmpeg拉流(写端一定要先启动,否则读端会阻塞式等待)
                g_ffmpeg_pid = start_ffmpeg_stream();
                if (g_ffmpeg_pid <= 0) {
                    fclose(g_pAudioPipe);
                    g_pAudioPipe = NULL;
                    g_audio_recv = 0;
                    printf("%s: Failed to start FFmpeg\n", __FUNCTION__);
                }
                else {
                    printf("%s: FFmpeg started with PID %d\n", __FUNCTION__, g_ffmpeg_pid);
                }
                // 打开管道文件
                g_pAudioPipe = fopen(AUDIO_PIPE_PATH, "rb");
                if (!g_pAudioPipe) {
                    perror("fopen audio pipe failed");
                    g_audio_recv = 0;
                    last_audio_recv = g_audio_recv;
                    continue;
                }
                printf("管道文件打开成功\n");
                // 设置管道属性
                if (fstat(fileno(g_pAudioPipe), &stFileInfo) == 0) {
                    if (S_ISFIFO(stFileInfo.st_mode)) {
                        bIsPipe = HI_TRUE;
                        printf("Opened FIFO pipe\n");
                        
                        // 设置读取超时1秒
                        struct timeval tv = { .tv_sec = 1, .tv_usec = 0 };
                        setsockopt(fileno(g_pAudioPipe), SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
                        
                        // 设置64KB缓冲区
                        setvbuf(g_pAudioPipe, NULL, _IOFBF, 65536);
                    }
                }
                printf("设置管道属性成功\n");
                
            } 
            else {
                printf("%s: Audio receive disabled\n", __FUNCTION__);
                
                // 停止FFmpeg拉流
                if (g_ffmpeg_pid > 0) {
                    stop_ffmpeg_stream(g_ffmpeg_pid);
                    g_ffmpeg_pid = -1;
                    printf("%s: FFmpeg stopped\n", __FUNCTION__);
                }
                
                // 关闭管道文件
                if (g_pAudioPipe) {
                    fclose(g_pAudioPipe);
                    g_pAudioPipe = NULL;
                }
                
                // 重置管道标志
                bIsPipe = HI_FALSE;
            }
            last_audio_recv = g_audio_recv;
        }

        // 如果音频接收关闭，等待信号
        if (g_audio_recv == 0) {
            sem_wait(&g_audioRecv_sem);
            if (g_Quit) break;
            continue;  // 状态可能已改变，重新检查
        }

        // 确保管道已准备好
        if (!g_pAudioPipe) {
            usleep(500000); // 等待100ms
            printf("dead lock\n");
            continue;
        }

        /* 从管道读取音频数据 */
        stAudioStream.pStream = pu8AudioStream;
        u32ReadLen = fread(stAudioStream.pStream, 1, u32Len, g_pAudioPipe);

        if (u32ReadLen <= 0) {
            if (bIsPipe) {
                if (feof(g_pAudioPipe)) {
                    printf("%s: Pipe EOF reached\n", __FUNCTION__);
                    s32Ret = HI_MPI_ADEC_SendEndOfStream(s32AdecChn, HI_FALSE);
                    if (s32Ret != HI_SUCCESS) {
                        printf("%s: HI_MPI_ADEC_SendEndOfStream failed!\n", __FUNCTION__);
                    }
                } 
                else if (ferror(g_pAudioPipe)) {
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        // 超时，清除错误状态后继续
                        clearerr(g_pAudioPipe);
                        usleep(10000);
                        continue;
                    } 
                    else {
                        // 严重错误
                        printf("%s: Pipe read error: %s\n", __FUNCTION__, strerror(errno));
                        break;
                    }
                }
            } 
            else {
                // 普通文件处理
                s32Ret = HI_MPI_ADEC_SendEndOfStream(s32AdecChn, HI_FALSE);
                if (s32Ret != HI_SUCCESS) {
                    printf("%s: HI_MPI_ADEC_SendEndOfStream failed!\n", __FUNCTION__);
                }
                fseek(g_pAudioPipe, 0, SEEK_SET);
                continue;
            }
        }

        /* 发送到音频解码器 */
        stAudioStream.u32Len = u32ReadLen;
        s32Ret = HI_MPI_ADEC_SendStream(s32AdecChn, &stAudioStream, HI_TRUE);
        printf("发送音频至解码器\n");
        if (s32Ret != HI_SUCCESS) {
            printf("%s: HI_MPI_ADEC_SendStream(%d) failed with %#x!\n", __FUNCTION__, s32AdecChn, s32Ret);
            break;
        }
    }

    // 清理资源
    free(pu8AudioStream);
    pu8AudioStream = HI_NULL;
    
    // 停止FFmpeg拉流
    if (g_ffmpeg_pid > 0) {
        stop_ffmpeg_stream(g_ffmpeg_pid);
    }
    
    // 关闭管道
    if (g_pAudioPipe) {
        fclose(g_pAudioPipe);
        g_pAudioPipe = NULL;
    }
    
    // 删除管道文件
    unlink(AUDIO_PIPE_PATH);
    printf("删除管道文件\n");

    return NULL;
}



static HI_VOID AUDIO_AdecAoInner(AUDIO_DEV AoDev, AO_CHN AoChn, ADEC_CHN AdChn)
{
    HI_S32 s32Ret;
    pthread_t AdecPid;
    FILE *pfd = NULL;

    s32Ret = SAMPLE_COMM_AUDIO_AoBindAdec(AoDev, AoChn, AdChn);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        return;
    }

    // pfd = SAMPLE_AUDIO_OpenAdecFile(AdChn, gs_enPayloadType);
    // if (pfd == NULL) {
    //     SAMPLE_DBG(HI_FAILURE);
    //     goto ADECAO_ERR0;
    // }

    // s32Ret = SAMPLE_COMM_AUDIO_CreateTrdFileAdec(AdChn, pfd);
    s32Ret = pthread_create(&AdecPid, 0, AUDIO_AdecProc, NULL);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        goto ADECAO_ERR0;
    }

    s32Ret = HI_MPI_AO_SetVolume(AoDev, 6);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }
    printf("音频解码线程创建成功\n");
    printf("bind adec:%d to ao(%d,%d) ok \n", AdChn, AoDev, AoChn);
    return;

ADECAO_ERR0:
    s32Ret = SAMPLE_COMM_AUDIO_AoUnbindAdec(AoDev, AoChn, AdChn);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }

    return;
}

/* function : file -> Adec -> Ao */
HI_S32 AUDIO_AdecAo(HI_VOID)
{
    HI_S32 s32Ret, s32AoChnCnt;
    const AO_CHN AoChn = 0;
    const ADEC_CHN AdChn = 0;
    AIO_ATTR_S stAioAttr;
    AUDIO_DEV AoDev = SAMPLE_AUDIO_INNER_AO_DEV;

    sample_audio_adec_ao_init_param(&stAioAttr);

    s32Ret = SAMPLE_COMM_AUDIO_StartAdec(AdChn, gs_enPayloadType);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        goto ADECAO_ERR3;
    }

    s32AoChnCnt = stAioAttr.u32ChnCnt; // 1
    s32Ret = SAMPLE_COMM_AUDIO_StartAo(AoDev, s32AoChnCnt, &stAioAttr, g_in_sample_rate, gs_bAioReSample);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        goto ADECAO_ERR2;
    }

    /* 这个在AUDIO_AiAenc中配置过了 */
    // s32Ret = SAMPLE_COMM_AUDIO_CfgAcodec(&stAioAttr);
    // if (s32Ret != HI_SUCCESS) {
    //     SAMPLE_DBG(s32Ret);
    //     goto ADECAO_ERR1;
    // }

    AUDIO_AdecAoInner(AoDev, AoChn, AdChn);
    return s32Ret;

ADECAO_ERR1:
    s32Ret = SAMPLE_COMM_AUDIO_StopAo(AoDev, s32AoChnCnt, gs_bAioReSample);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }
ADECAO_ERR2:
    s32Ret = SAMPLE_COMM_AUDIO_StopAdec(AdChn);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }

ADECAO_ERR3:
    return s32Ret;
}

void Audio_Init(void)
{
#ifdef AUDIO_SEND_ON

#ifndef HI_VQE_USE_STATIC_MODULE_REGISTER
    SAMPLE_AUDIO_AddLibPath();
#endif
    sem_init(&g_audio_sem, 0, 0); // 初始信号量值为0
    sem_init(&g_audioRecv_sem,0,0);
    // 初始化音频编解码器
    HI_MPI_AENC_AacInit(); // 注册一个 AAC 编码器到 AENC（音频编码）系统中
    HI_MPI_ADEC_AacInit();

#endif
}

void Audio_DeInit(void)
{
#ifdef AUDIO_SEND_ON

    HI_MPI_AENC_AacDeInit();
    HI_MPI_ADEC_AacDeInit();

#endif
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */