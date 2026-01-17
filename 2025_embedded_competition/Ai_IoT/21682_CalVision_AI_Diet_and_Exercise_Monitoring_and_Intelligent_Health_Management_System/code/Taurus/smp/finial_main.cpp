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
 
#include <iostream>
#include "unistd.h"
#include "sdk.h"
#include "finial_media_ai.h"
#include "sample_media_opencv.h"
#include <poll.h>
#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/fcntl.h>
#include "sample_audio.h"

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <pthread.h>
#include <errno.h>
#include <signal.h>
#include <limits.h>
#include "sample_comm.h"
#include "acodec.h"
#include "audio_aac_adp.h"
#include "audio_dl_adp.h"
#include "hi_resampler_api.h"

using namespace std;

#define MSG(args...) printf(args)

volatile int g_gpio_running = 1;  // 控制线程运行标志
int gpio1_fd = -1;                // GPIO1的文件描述符
int gpio2_fd = -1;                // GPIO2的文件描述符
// 全局变量
pthread_t g_audio_thread = 0;         // 音频处理线程ID
volatile HI_BOOL g_stop_audio_thread = HI_FALSE; // 停止音频线程标志
// ==== 新增全局变量 ====
enum OperationMode {
    MODE_HAND_DETECTION = 0,  // 手势识别模式
    MODE_AUDIO_PROCESSING     // 音频处理模式
};
volatile OperationMode g_current_mode = MODE_HAND_DETECTION;  // 当前操作模式
volatile HI_BOOL g_stop_hand_thread = HI_FALSE;               // 停止手势识别线程标志
pthread_t hand_classify_thread;  // 添加手势识别线程

typedef enum {
    EAGE_0 = 0,
    EAGE_1,
    EAGE_2,
    EAGE_3
} GPioEage;
/*
 * @berf 用于将指定编号的引脚导出，作为GPIO使用
 * @param pin:指定导出的引脚
 *
 * @berf It is used to export the pin with the specified number and use it as GPIO
 * @param pin: Specify the exported pin
 */
static int GpioExport(int pin)
{
    char buffer[64] = {0};
    int len = -1;
    int fd = -1;

    fd = open("/sys/class/gpio/export", O_WRONLY);
    if (fd < 0) {
        MSG("Failed to open export for writing!\n");
        close(fd);
        return -1;
    }

    len = snprintf_s(buffer, sizeof(buffer), sizeof(buffer) - 1, "%d", pin);
    if (len < 0) {
        MSG("printf msg failed\r\n");
    }
    if (write(fd, buffer, len) < 0) {
        MSG("Failed to export gpio!");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

/*
 * @berf 用于将导出的GPIO删除掉
 * @param pin:指定删除的引脚
 *
 * @berf Used to delete the exported GPIO
 * @param pin: Specifies the pin to delete
 */
static int GpioUnexport(int pin)
{
    char buffer[64] = {0};
    int len = -1;
    int fd = -1;

    fd = open("/sys/class/gpio/unexport", O_WRONLY);
    if (fd < 0) {
        MSG("Failed to open unexport for writing!\n");
        close(fd);
        return -1;
    }

    len = snprintf_s(buffer, sizeof(buffer), sizeof(buffer) - 1, "%d", pin);
    if (len < 0) {
        MSG("printf msg failed\r\n");
    }
    if (write(fd, buffer, len) < 0) {
        MSG("Failed to unexport gpio!");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

/*
 * direction设置输出还是输入模式，0-->IN为输入，1-->OUT为输出
 * direction sets the output or input mode, 0-->IN is input, 1-->OUT is output
 */
static int GpioDirection(int pin, int dir)
{
    static const char dirStr[] = "in\0out";
    char path[64] = {0};
    int fd = -1;

    int len = snprintf_s(path, sizeof(path), sizeof(path) - 1, "/sys/class/gpio/gpio%d/direction", pin);
    if (len < 0) {
        MSG("printf msg failed\r\n");
    }
    fd = open(path, O_WRONLY);
    if (fd < 0) {
        MSG("Failed to open gpio direction for writing!\n");
        close(fd);
        return -1;
    }

    if (write(fd, &dirStr[dir == 0 ? 0 : 3], dir == 0 ? 2 : 3) < 0) { /* 3, 2, 3 gpio register */
        MSG("Failed to set direction!\n");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

/*
 * @brief 设置输出值
 * @param pin: 引脚
 * @param value: 输出值
 *
 * @brief set output value
 * @param pin: pin
 * @param value: output value
 */
static int GpioWrite(int pin, int value)
{
    static const char valuesStr[] = "01";
    char path[64] = {0};
    int fd = -1;

    int len = snprintf_s(path, sizeof(path), sizeof(path) - 1, "/sys/class/gpio/gpio%d/value", pin);
    if (len < 0) {
        MSG("printf Msg failed\r\n");
    }
    fd = open(path, O_WRONLY);
    if (fd < 0) {
        MSG("Failed to open gpio value for writing!\n");
        close(fd);
        return -1;
    }

    if (write(fd, &valuesStr[value == 0 ? 0 : 1], 1) < 0) { /* 1, 1 gpio register */
        MSG("Failed to write value!\n");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

/*
 * @brief 读取输入值
 * @param pin: 引脚
 *
 * @brief reads the input value
 * @param pin: pin
 */
static int GpioRead(int pin)
{
    char path[64] = {0};
    char value_str[3] = {0};
    int fd = -1;

    int len = snprintf_s(path, sizeof(path), sizeof(path) - 1, "/sys/class/gpio/gpio%d/value", pin);
    if (len < 0) {
        MSG("printf msg failed\r\n");
    }
    fd = open(path, O_RDONLY);
    if (fd < 0) {
        MSG("Failed to open gpio value for reading!\n");
        close(fd);
        return -1;
    }

    if (read(fd, value_str, 3) < 0) { /* 3: gpio register */
        MSG("Failed to read value!\n");
        close(fd);
        return -1;
    }

    close(fd);
    return (atoi(value_str));
}

/*
 * none表示引脚为输入，不是中断引脚
 * rising表示引脚为中断输入，上升沿触发
 * falling表示引脚为中断输入，下降沿触发
 * both表示引脚为中断输入，边沿触发
 *
 * none indicates that the pin is an input, not an interrupt pin
 * rising indicates that the pin is an interrupt input and is triggered by a rising edge
 * falling means that the pin is an interrupt input, triggered by a falling edge
 * both indicates that the pin is an interrupt input, edge-triggered
 * 0-->none, 1-->rising, 2-->falling, 3-->both
 */
static int GpioEdge(int pin, int edge)
{
    const char dirStr[] = "none\0rising\0falling\0both";
    char ptr = 0;
    char path[64] = {0};
    int fd = -1;

    switch (edge) {
        case EAGE_0:
            ptr = 0;
            break;
        case EAGE_1:
            ptr = 5; /* 5: gpio register */
            break;
        case EAGE_2:
            ptr = 12; /* 12: gpio register */
            break;
        case EAGE_3:
            ptr = 20; /* 20: gpio register */
            break;
        default:
            ptr = 0;
    }
    int len = snprintf_s(path, sizeof(path), sizeof(path) - 1, "/sys/class/gpio/gpio%d/edge", pin);
    if (len < 0) {
        MSG("printf Msg failed\r\n");
    }

    fd = open(path, O_WRONLY);
    if (fd < 0) {
        MSG("Failed to open gpio edge for writing!\n");
        close(fd);
        return -1;
    }

    if (write(fd, &dirStr[ptr], strlen(&dirStr[ptr])) < 0) {
        MSG("Failed to set edge!\n");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

/*
 * 初始化按键1
 * Initialize button 1
 */
void InitGpio1(void)
{
    MSG("\n =============== InitGpio1 start ========== \n");
    GpioUnexport(1); /* 1: gpio pin */
    GpioExport(1); /* 1: gpio pin */
    GpioDirection(1, 0); /* 1, 0: gpio pin */
    GpioEdge(1, 2); /* 1, 2: gpio pin */
    MSG("\n =============== InitGpio1 end ========== \n");
}

/*
 * 初始化按键2
 * Initialize button 2
 */
void InitGpio2(void)
{
    MSG("\n =============== InitGpio2 start ========== \n");
    GpioUnexport(2); /* 2: gpio pin */
    GpioExport(2); /* 2: gpio pin */
    GpioDirection(2, 0); /* 2, 0: gpio pin */
    GpioEdge(2, 2); /* 2, 2: gpio pin */
    MSG("\n =============== InitGpio2 end ========== \n");
}

int GPIO_main(void)
{
    /*
     * 按键初始化定义
     * Key initialization definition
     */
    int gpio1_fd = -1;
    int gpio2_fd = -1;
    int ret1     = -1;
    int ret2     = -1;
    char key1_value[10];
    char key2_value[10];

    InitGpio1();
    InitGpio2();

    gpio1_fd = open("/sys/class/gpio/gpio1/value", O_RDONLY);
    if (gpio1_fd < 0)
    {
        MSG("Failed to open gpio1 !\n");
    }

    gpio2_fd = open("/sys/class/gpio/gpio2/value", O_RDONLY);
    if (gpio2_fd < 0)
    {
        MSG("Failed to open gpio1 !\n");
    }

    while(1)
    {
        memset(key1_value, 0, sizeof(key1_value));
        lseek(gpio1_fd, 0, SEEK_SET);
        ret1 = read(gpio1_fd, key1_value, sizeof(key1_value));
        if ((key1_value[0] - '0') == 0) {
            MSG("F2 is pressed\n");
        }

        memset(key2_value, 0, sizeof(key2_value));
        lseek(gpio2_fd, 0, SEEK_SET);
        ret2 = read(gpio2_fd, key2_value, sizeof(key2_value));
        if ((key2_value[0] - '0') == 0) {
            MSG("F1 is pressed\n");
        }
        usleep(5);
    }

    return 0;
}

#define SAMPLE_DBG(s32Ret)                                                          \
    do {                                                                            \
        printf("s32Ret = %#x, fuc:%s, line:%d\n", s32Ret, __FUNCTION__, __LINE__);  \
    } while (0)


// // GPIO监控线程函数
// void *GPIO_MonitorThread(void *arg)
// {
//     char key1_value[10];
//     char key2_value[10];

//     MSG("\nGPIO Monitor Thread Started\n");

//     while (g_gpio_running) {
//         memset(key1_value, 0, sizeof(key1_value));
//         lseek(gpio1_fd, 0, SEEK_SET);
//         if (read(gpio1_fd, key1_value, sizeof(key1_value)) > 0) {
//             if ((key1_value[0] - '0') == 0) {
//                 MSG("F2 pressed - Handling action\n");
//                 // 这里添加按键1的处理逻辑
//             }
//         }

//         memset(key2_value, 0, sizeof(key2_value));
//         lseek(gpio2_fd, 0, SEEK_SET);
//         if (read(gpio2_fd, key2_value, sizeof(key2_value)) > 0) {
//             if ((key2_value[0] - '0') == 0) {
//                 MSG("F1 pressed - Handling action\n");
//                 // 这里添加按键2的处理逻辑
//             }
//         }
//         usleep(50000); // 50ms轮询间隔，减少CPU占用
//     }

//     // 线程退出前的清理工作
//     close(gpio1_fd);
//     close(gpio2_fd);
//     GpioUnexport(1);
//     GpioUnexport(2);
//     MSG("GPIO Monitor Thread Exited\n");
//     return NULL;
// }

HI_VOID SAMPLE_AUDIO_StartAdecAo_Main(HI_BOOL bSendAdec, AUDIO_DEV AoDev, AENC_CHN AeChn, AIO_ATTR_S *pstAioAttr)
{
    HI_S32 s32Ret, s32AoChnCnt;
    const AO_CHN AoChn = 0;
    const ADEC_CHN AdChn = 0;
    FILE *pfd = NULL;

    if (bSendAdec == HI_TRUE) {
        s32Ret = SAMPLE_COMM_AUDIO_StartAdec(AdChn, gs_enPayloadType);
        if (s32Ret != HI_SUCCESS) {
            return;
        }

        s32AoChnCnt = pstAioAttr->u32ChnCnt;
        s32Ret = SAMPLE_COMM_AUDIO_StartAo(AoDev, s32AoChnCnt, pstAioAttr, g_in_sample_rate, gs_bAioReSample);
        if (s32Ret != HI_SUCCESS) {
            goto STOP_ADEC;
        }

        pfd = SAMPLE_AUDIO_OpenAencFile(AdChn, gs_enPayloadType);
        if (pfd == NULL) {
            SAMPLE_DBG(HI_FAILURE);
            goto STOP_AO;
        }
        s32Ret = SAMPLE_COMM_AUDIO_CreateTrdAencAdec(AeChn, AdChn, pfd);
        if (s32Ret != HI_SUCCESS) {
            (HI_VOID)fclose(pfd);
            pfd = HI_NULL;
            SAMPLE_DBG(s32Ret);
            goto STOP_AO;
        }

        s32Ret = SAMPLE_COMM_AUDIO_AoBindAdec(AoDev, AoChn, AdChn);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_DBG(s32Ret);
            goto DESTORY_AENC_THREAD;
        }

        printf("bind adec:%d to ao(%d,%d) ok \n", AdChn, AoDev, AoChn);
    }

    // 替换原来的wait_for_exit()调用
    printf("ADEC/AO started. Press F1 to stop.\n");
    
    struct timespec sleepTime;
    sleepTime.tv_sec = 0;
    sleepTime.tv_nsec = 100000000; // 100ms
    
    while (g_stop_audio_thread == HI_FALSE) {
        nanosleep(&sleepTime, NULL);
    }
    
    printf("Stopping ADEC/AO...\n");

    if (bSendAdec == HI_TRUE) {
        s32Ret = SAMPLE_COMM_AUDIO_AoUnbindAdec(AoDev, AoChn, AdChn);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_DBG(s32Ret);
        }

    DESTORY_AENC_THREAD:
        (HI_VOID)SAMPLE_COMM_AUDIO_DestroyTrdAencAdec(AdChn);

    STOP_AO:
        (HI_VOID)SAMPLE_COMM_AUDIO_StopAo(AoDev, s32AoChnCnt, gs_bAioReSample);

    STOP_ADEC:
        (HI_VOID)SAMPLE_COMM_AUDIO_StopAdec(AdChn);
    }
}

// 新增：带停止标志的音频处理函数
static HI_S32 SAMPLE_AUDIO_AiAenc_WithStopFlag(HI_VOID)
{
    HI_S32 s32Ret = HI_SUCCESS;
    HI_S32 s32AiChnCnt;
    HI_S32 s32AencChnCnt;
    AIO_ATTR_S stAioAttr;
    AUDIO_DEV AiDev = SAMPLE_AUDIO_INNER_AI_DEV;
    AUDIO_DEV AoDev = SAMPLE_AUDIO_INNER_AO_DEV;
    
    volatile HI_BOOL *pbStopFlag = &g_stop_audio_thread;

    sample_audio_ai_aenc_init_param(&stAioAttr);

    /* step 1: start Ai (带终止检查) */
    s32AiChnCnt = stAioAttr.u32ChnCnt;
    if (*pbStopFlag == HI_FALSE) {
        s32Ret = SAMPLE_COMM_AUDIO_StartAi(AiDev, s32AiChnCnt, &stAioAttr, g_out_sample_rate, gs_bAioReSample, NULL, 0);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_DBG(s32Ret);
            goto EXIT;
        }
    }

    /* step 2: config audio codec (带终止检查) */
    if (*pbStopFlag == HI_FALSE) {
        s32Ret = SAMPLE_COMM_AUDIO_CfgAcodec(&stAioAttr);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_DBG(s32Ret);
            goto STOP_AI;
        }
    }

    /* step 3: start Aenc (带终止检查) */
    if (*pbStopFlag == HI_FALSE) {
        s32AencChnCnt = stAioAttr.u32ChnCnt >> (HI_U32)stAioAttr.enSoundmode;
        s32Ret = SAMPLE_COMM_AUDIO_StartAenc(s32AencChnCnt, &stAioAttr, gs_enPayloadType);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_DBG(s32Ret);
            goto STOP_AI;
        }
    }

    /* 关键修改：添加自定义音频处理循环 */
    if (*pbStopFlag == HI_FALSE) 
    {
        // 绑定AI和AENC通道
        for (HI_S32 i = 0; i < s32AencChnCnt; i++) {
            AENC_CHN AeChn = i;
            AI_CHN AiChn = i;

            if (gs_bUserGetMode == HI_TRUE) {
                s32Ret = SAMPLE_COMM_AUDIO_CreateTrdAiAenc(AiDev, AiChn, AeChn);
            } else {
                s32Ret = SAMPLE_COMM_AUDIO_AencBindAi(AiDev, AiChn, AeChn);
            }
            
            if (s32Ret != HI_SUCCESS) {
                SAMPLE_DBG(s32Ret);
                // 改为直接执行解绑定，不通过goto
                // 首先解绑已绑定的通道
                for (HI_S32 j = 0; j < i; j++) {
                    AI_CHN AiChnTmp = j;
                    AENC_CHN AeChnTmp = j;
                    if (gs_bUserGetMode == HI_TRUE) {
                        SAMPLE_COMM_AUDIO_DestroyTrdAi(AiDev, AiChnTmp);
                    } else {
                        SAMPLE_COMM_AUDIO_AencUnbindAi(AiDev, AiChnTmp, AeChnTmp);
                    }
                }
                // 继续到停止部分
                goto STOP_AENC;
            }
            
            printf("Ai(%d,%d) bind to AencChn:%d ok!\n", AiDev, AiChn, AeChn);
        }

        // 启动ADEC和AO
        if (s32AencChnCnt > 0 && g_stop_audio_thread == HI_FALSE) {
            SAMPLE_AUDIO_StartAdecAo_Main(HI_TRUE, AoDev, 0, &stAioAttr);
        }
        
        // 简化主处理循环
        printf("Audio processing started, press F1 to stop\n");
        const HI_U32 loopsBetweenChecks = 50;
        HI_U32 loopCounter = 0;
        
        while (*pbStopFlag == HI_FALSE)
        {
            usleep(50000); // 减少休眠时间到50ms
            if (++loopCounter >= loopsBetweenChecks) {
                loopCounter = 0;
                printf("Audio processing active...\n");
            }
        }
        
        printf("Stopping audio processing\n");
        
        // 解绑定所有通道
        for (HI_S32 i = 0; i < s32AencChnCnt; i++) {
            AI_CHN AiChn = i;
            AENC_CHN AeChn = i;
            
            if (gs_bUserGetMode == HI_TRUE) {
                s32Ret = SAMPLE_COMM_AUDIO_DestroyTrdAi(AiDev, AiChn);
            } else {
                s32Ret = SAMPLE_COMM_AUDIO_AencUnbindAi(AiDev, AiChn, AeChn);
            }
            
            if (s32Ret != HI_SUCCESS) {
                SAMPLE_DBG(s32Ret);
            }
        }
    }

STOP_AENC:
    /* step 4: 只有正常运行时才停止Aenc */
    if (*pbStopFlag == HI_FALSE) {
        s32Ret = SAMPLE_COMM_AUDIO_StopAenc(s32AencChnCnt);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_DBG(s32Ret);
        }
    }
    s32Ret = SAMPLE_COMM_AUDIO_StopAenc(s32AencChnCnt);

STOP_AI:

    if (*pbStopFlag == HI_FALSE) {
        s32Ret = SAMPLE_COMM_AUDIO_StopAenc(s32AencChnCnt);
        printf("12\n34\n56\n78\n");
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_DBG(s32Ret);
        }
    }
    s32Ret = SAMPLE_COMM_AUDIO_StopAenc(s32AencChnCnt);
    s32Ret = SAMPLE_COMM_AUDIO_StopAi(AiDev, s32AiChnCnt, gs_bAioReSample, HI_FALSE);
    s32Ret = SAMPLE_COMM_AUDIO_StopAi(AiDev, s32AiChnCnt, gs_bAioReSample, HI_TRUE);
    printf("12\n34\n56\n78\n");
    /* step 5: 安全停止AI */
    if (*pbStopFlag == HI_FALSE) {
        s32Ret = SAMPLE_COMM_AUDIO_StopAi(AiDev, s32AiChnCnt, gs_bAioReSample, HI_FALSE);
    } else {
        // 当由停止标志触发时，强制禁用设备
        s32Ret = SAMPLE_COMM_AUDIO_StopAi(AiDev, s32AiChnCnt, gs_bAioReSample, HI_TRUE);
    }

    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }
    
    // 增加延迟确保设备完全关闭
    usleep(100000); // 100ms

EXIT:
    return s32Ret;
}

// 修改音频线程函数
void* AudioThreadFunc(void* arg) {
    HI_MPI_AENC_AacInit();
    HI_MPI_ADEC_AacInit();

    printf("Audio thread started\n");
    SAMPLE_AUDIO_AiAenc_WithStopFlag();
    printf("Audio thread exited\n");

    HI_MPI_AENC_AacDeInit();
    HI_MPI_ADEC_AacDeInit();

    HI_S32 s32Ret = HI_MPI_AI_Disable(0); // 禁用设备0
    if (s32Ret != HI_SUCCESS) {
        printf("Warning: HI_MPI_AI_Disable(0) failed: %#x\n", s32Ret);
    }
    return NULL;
}

// 修改后的GPIO监控线程
void* GPIO_MonitorThread(void* arg) {
    struct pollfd fds[2];
    char buffer[10];
    bool audio_thread_running = false;

    printf("GPIO Monitor Thread Started\n");
    
    // 初始化poll结构
    fds[0].fd = gpio1_fd; // F2
    fds[0].events = POLLPRI | POLLERR;
    fds[0].revents = 0;
    
    fds[1].fd = gpio2_fd; // F1
    fds[1].events = POLLPRI | POLLERR;
    fds[1].revents = 0;
    
    // 设置初始位置
    lseek(fds[0].fd, 0, SEEK_SET);
    lseek(fds[1].fd, 0, SEEK_SET);
    
    while (g_gpio_running)
    {
        // 使用poll等待事件，100ms超时
        int ret = poll(fds, 2, 100);
        
        if (ret < 0) {
            perror("poll error");
            continue;
        }
        
        if (ret == 0) {
            // 超时，无事件发生
            continue;
        }
        
        // 检查每个GPIO的事件
        for (int i = 0; i < 2; i++) {
            if (fds[i].revents & POLLPRI) {
                lseek(fds[i].fd, 0, SEEK_SET);
                int len = read(fds[i].fd, buffer, sizeof(buffer)-1);
                if (len > 0) {
                    buffer[len] = '\0';
                    int value = atoi(buffer);
                    
                    if (value == 0) { // 按键按下
                        if (i == 0) { // F2
                            printf("F2 pressed - Starting audio thread\n");
                            if (!audio_thread_running) {
                                g_stop_audio_thread = HI_FALSE;
                                if (pthread_create(&g_audio_thread, NULL, AudioThreadFunc, NULL) == 0) {
                                    audio_thread_running = true;
                                    printf("Audio thread started\n");
                                }
                            }
                        } else { // F1
                            printf("F1 pressed - Stopping audio thread\n");
                            if (audio_thread_running) {
                                g_stop_audio_thread = HI_TRUE;
                                pthread_join(g_audio_thread, NULL);

                                g_audio_thread = 0;
                                audio_thread_running = false;
                                printf("Audio thread stopped\n");
                            }
                        }
                        
                        // 等待按键释放
                        while (value == 0) {
                            usleep(20000); // 20ms
                            lseek(fds[i].fd, 0, SEEK_SET);
                            read(fds[i].fd, buffer, sizeof(buffer)-1);
                            value = atoi(buffer);
                        }
                    }
                }
            }
        }
    }

    // 清理资源
    close(gpio1_fd);
    close(gpio2_fd);
    GpioUnexport(1);
    GpioUnexport(2);
    
    printf("GPIO Monitor Thread Exited\n");

    return NULL;
}

void* HandClassifyThread(void* arg) {
    printf("Starting hand classify thread\n");
    SAMPLE_MEDIA_HAND_CLASSIFY();
    printf("Hand classify thread exited\n");
    return NULL;
}

/*
 * 函数：显示用法
 * function: show usage
 */
static void SAMPLE_AI_Usage(char* pchPrgName)
{
    printf("Usage : %s <index> \n", pchPrgName);
    printf("index:\n");
    printf("\t 0) cnn trash_classify(resnet18).\n");
    printf("\t 1) hand classify(yolov2+resnet18).\n");
    printf("\t 2) tennis detect(opencv).\n");
}

/*
 * 函数：ai sample主函数
 * function : ai sample main function
 */
int main(int argc, char *argv[])
{
    HI_S32 s32Ret = HI_FAILURE;
    sample_media_opencv mediaOpencv;
    if (argc < 2 || argc > 2) { // 2: argc indicates the number of parameters
        SAMPLE_AI_Usage(argv[0]);
        return HI_FAILURE;
    }

    if (!strncmp(argv[1], "-h", 2)) { // 2: used to compare the first 2 characters
        SAMPLE_AI_Usage(argv[0]);
        return HI_SUCCESS;
    }
    sdk_init();
    /*
     * MIPI为GPIO55，开启液晶屏背光
     * MIPI is GPIO55, Turn on the backlight of the LCD screen
     */
    system("cd /sys/class/gpio/;echo 55 > export;echo out > gpio55/direction;echo 1 > gpio55/value");

    switch (*argv[1]) {
        case '1':
            // 初始化全局变量
            g_gpio_running = 1;
            g_stop_audio_thread = HI_FALSE;
            g_stop_hand_thread = HI_FALSE;

            // 初始化GPIO
            InitGpio1();
            InitGpio2();
            
            // 打开GPIO值文件
            gpio1_fd = open("/sys/class/gpio/gpio1/value", O_RDONLY);
            if (gpio1_fd < 0) {
                MSG("Failed to open gpio1!\n");
            }
            
            gpio2_fd = open("/sys/class/gpio/gpio2/value", O_RDONLY);
            if (gpio2_fd < 0) {
                MSG("Failed to open gpio2!\n");
            }

            // 确保音频标志初始化为FALSE
            g_stop_audio_thread = HI_FALSE;
            
            // 创建GPIO监控线程
            pthread_t gpio_thread;
            pthread_create(&gpio_thread, NULL, GPIO_MonitorThread, NULL);

            struct sched_param param;
            param.sched_priority = sched_get_priority_max(SCHED_FIFO);
            pthread_setschedparam(gpio_thread, SCHED_FIFO, &param);

            // 创建手势识别线程
            pthread_create(&hand_classify_thread, NULL, HandClassifyThread, NULL);
            
            // 添加以下部分：等待用户输入以终止程序
            printf("Press Enter key to exit...\n");
            getchar(); // 等待回车键
            
            // 设置退出标志
            g_gpio_running = 0;   // 通知GPIO线程退出
            g_stop_audio_thread = HI_TRUE;  // 通知音频线程退出

            // 等待线程结束
            pthread_join(gpio_thread, NULL);
            printf("GPIO监控线程已退出\n");

            // 等待手势识别线程结束
            pthread_join(hand_classify_thread, NULL);
            printf("手势识别线程已退出\n");
            
            // 如果有活动的音频线程，也等待它结束
            if (g_audio_thread != 0) {
                pthread_join(g_audio_thread, NULL);
                printf("音频线程已退出\n");
            }

            // 关闭文件描述符
            close(gpio1_fd);
            close(gpio2_fd);
            printf("GPIO文件已关闭\n");

            // 取消GPIO导出
            GpioUnexport(1);
            GpioUnexport(2);
            printf("GPIO已取消导出\n");
            break;
        default:
            SAMPLE_AI_Usage(argv[0]);
            break;
    }

    sdk_exit();
    // 在程序退出位置添加完整的清理
    SAMPLE_PRT("\nsdk exit success\n");

    return s32Ret;
}
