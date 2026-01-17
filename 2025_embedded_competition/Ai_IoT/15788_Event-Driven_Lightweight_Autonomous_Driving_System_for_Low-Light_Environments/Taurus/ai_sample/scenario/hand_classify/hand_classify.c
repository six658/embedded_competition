/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * 该文件提供了基于yolov2的手部检测以及基于resnet18的手势识别，属于两个wk串行推理。
 * 该文件提供了手部检测和手势识别的模型加载、模型卸载、模型推理以及AI flag业务处理的API接口。
 * 若一帧图像中出现多个手，我们通过算法将最大手作为目标手送分类网进行推理，
 * 并将目标手标记为绿色，其他手标记为红色。
 *
 * This file provides hand detection based on yolov2 and gesture recognition based on resnet18,
 * which belongs to two wk serial inferences. This file provides API interfaces for model loading,
 * model unloading, model reasoning, and AI flag business processing for hand detection
 * and gesture recognition. If there are multiple hands in one frame of image,
 * we use the algorithm to use the largest hand as the target hand for inference,
 * and mark the target hand as green and the other hands as red.
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <sys/prctl.h>  // 添加此头文件以解决PR_SET_NAME未定义的问题
#include <unistd.h>     // 添加用于access函数
#include <sys/stat.h>   // 添加用于stat函数
#include <fcntl.h>     // 新增: fcntl 设置非阻塞

// --- 开始: 新增UDP代码 ---
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
// --- 结束: 新增UDP代码 ---

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "yolov2_hand_detect.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "misc_util.h"
#include "hisignalling.h"

//6.3新增
#include "osd_img.h"
#include "posix_help.h"
#include "audio_aac_adp.h"
#include "base_interface.h"
#include "audio_test.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define HAND_FRM_WIDTH     640
#define HAND_FRM_HEIGHT    384
#define DETECT_OBJ_MAX     32
#define RET_NUM_MAX        4
#define DRAW_RETC_THICK    8   // Draw the width of the line
#define WIDTH_LIMIT        32
#define HEIGHT_LIMIT       32
#define IMAGE_WIDTH        224  // The resolution of the model IMAGE sent to the classification is 224*224
#define IMAGE_HEIGHT       224
#define MODEL_FILE_GESTURE    "/userdata/models/hand_classify/hand_gesture.wk" // darknet framework wk model
#define SCORE_MAX          4096

// 配置参数
#define AUDIO_FRAME 5           // 降低音频播放间隔，便于测试 (原值为150，现在改为5)
#define MULTIPLE_OF_EXPANSION 100
#define AUDIO_SCORE 30          // 控制音频播放的分数阈值 (降低阈值以便于测试)
#define UNKOWN_WASTE 999
#define BUFFER_SIZE 16
#define COMMAND_INTERVAL 30     // 控制命令发送的间隔帧数
#define AUDIO_DIR "/userdata/aac_file"  // 音频文件目录
#define LIGHT_SENSOR_DEV "/sys/devices/platform/media/120e0000.adc/iio:device0/in_voltage0_raw"
#define LIGHT_DETECT_INTERVAL 10  /* 每 LIGHT_DETECT_INTERVAL 帧读取一次光照 */

// --- 开始: 新增UDP代码 ---
// 3861的默认IP地址，根据实际情况修改
#define UDP_SERVER_IP "172.20.10.4"
// --- 结束: 新增UDP代码 ---

/* ---------------------------------------------------------------------------
 * 3861 -> 3561 ULTRA snapshot support (definitions & forward declarations)
 * ---------------------------------------------------------------------------*/
#define ULTRA_PORT            5568            /* 3861 上报障碍信息的端口 */
#define PC_SNAPSHOT_IP        "172.20.10.3"   /* 修改为实际 PC 的 IP */
#define PC_SNAPSHOT_PORT      6000            /* PC 监听图片的端口 (TCP) */

static int  g_ultraSock = -1;        // ULTRA 监听 socket (非阻塞)
static volatile HI_BOOL g_needSnapshot = HI_FALSE;  // 本帧需要抓图

static HI_S32 InitUltraSocket(void);
static void   CloseUltraSocket(void);
static void   PollUltraMessage(void);
static void   SendYUV420Frame(const IVE_IMAGE_S *pImg);
/* ---------------------------------------------------------------------------*/

// 全局变量
static RecogNumInfo recogInfo[RET_NUM_MAX] = {0};
static int g_audioFrameCount = 0;  // 音频帧计数器
static int g_num = -1;             // 当前播放的音频ID
static HI_BOOL g_audioInitialized = HI_FALSE;  // 音频是否已初始化
static HI_BOOL g_audioTestDone = HI_FALSE;     // 是否已执行音频测试

static IVE_IMAGE_S img;
static DetectObjInfo objs[DETECT_OBJ_MAX] = {0};
static RectBox boxs[DETECT_OBJ_MAX] = {0};
static RectBox objBoxs[DETECT_OBJ_MAX] = {0};
static RectBox remainingBoxs[DETECT_OBJ_MAX] = {0};
static RectBox cnnBoxs[DETECT_OBJ_MAX] = {0}; // Store the results of the classification network

int uartFd = 0;

// 命令控制相关变量
static int g_lastCommand = -1;        // 上一次发送的命令
static int g_frameCounter = 0;        // 帧计数器
static int g_lightAdcFd = -1;        // 光敏 ADC 文件描述符
static int g_lightFrameCnt = 0;      // 光照帧计数器

// --- 开始: 新增UDP代码 ---
// UDP全局变量
static int g_udpSocket = -1;
static struct sockaddr_in g_serverAddr;
static HI_BOOL g_udpInitialized = HI_FALSE;

// 初始化UDP客户端
static HI_S32 InitUdpClient(const char* serverIp)
{
    if (g_udpInitialized) {
        SAMPLE_PRT("UDP client already initialized\n");
        return HI_SUCCESS;
    }

    // 创建UDP套接字
    g_udpSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (g_udpSocket < 0) {
        SAMPLE_PRT("Failed to create UDP socket: %s\n", strerror(errno));
        return HI_FAILURE;
    }

    // 配置服务器地址
    memset(&g_serverAddr, 0, sizeof(g_serverAddr));
    g_serverAddr.sin_family = AF_INET;
    g_serverAddr.sin_port = htons(5566); // 3861上的UDP端口
    if (inet_pton(AF_INET, serverIp, &g_serverAddr.sin_addr) <= 0) {
        SAMPLE_PRT("Invalid server IP address: %s\n", serverIp);
        close(g_udpSocket);
        g_udpSocket = -1;
        return HI_FAILURE;
    }

    g_udpInitialized = HI_TRUE;
    SAMPLE_PRT("UDP client initialized successfully, target: %s:5566\n", serverIp);
    return HI_SUCCESS;
}

// 发送UDP命令
static HI_VOID SendUdpCommand(int command)
{
    if (!g_udpInitialized || g_udpSocket < 0) {
        SAMPLE_PRT("UDP not initialized, cannot send command\n");
        return;
    }

    char cmdBuffer[16];
    snprintf(cmdBuffer, sizeof(cmdBuffer), "CMD:%d\r\n", command);
    
    ssize_t sent = sendto(g_udpSocket, cmdBuffer, strlen(cmdBuffer), 0,
                       (struct sockaddr*)&g_serverAddr, sizeof(g_serverAddr));
                       
    if (sent < 0) {
        SAMPLE_PRT("Failed to send UDP command: %s\n", strerror(errno));
    } else {
        SAMPLE_PRT("UDP command sent: %s\n", cmdBuffer);
    }
}

// 关闭UDP连接
static HI_VOID CloseUdpClient(void)
{
    if (g_udpSocket >= 0) {
        close(g_udpSocket);
        g_udpSocket = -1;
    }
    g_udpInitialized = HI_FALSE;
    SAMPLE_PRT("UDP client closed\n");
}
// --- 结束: 新增UDP代码 ---

/*
 * 验证目录是否存在，如不存在则尝试创建
 */
static HI_S32 EnsureDirectoryExists(const char *dirPath)
{
    struct stat st = {0};
    if (stat(dirPath, &st) == -1) {
        SAMPLE_PRT("Directory %s does not exist, attempting to create...\n", dirPath);
        if (mkdir(dirPath, 0755) == -1) {
            SAMPLE_PRT("Failed to create directory %s: %s\n", dirPath, strerror(errno));
            return HI_FAILURE;
        }
        SAMPLE_PRT("Created directory %s successfully\n", dirPath);
    } else {
        SAMPLE_PRT("Directory %s exists\n", dirPath);
    }
    return HI_SUCCESS;
}

/*
 * 验证音频文件是否存在且可读
 */
static HI_S32 ValidateAudioFiles(void)
{
    HI_S32 validFiles = 0;
    HI_S32 totalFiles = 12; // 根据代码中的类别数量确定
    
    SAMPLE_PRT("Validating audio files in %s...\n", AUDIO_DIR);
    
    // 确保音频目录存在
    if (EnsureDirectoryExists(AUDIO_DIR) != HI_SUCCESS) {
        SAMPLE_PRT("Audio directory validation failed\n");
        return 0;
    }
    
    // 检查每个音频文件
    for (int i = 0; i < totalFiles; i++) {
        char filePath[128];
        snprintf(filePath, sizeof(filePath), "%s/%d.aac", AUDIO_DIR, i);
        
        if (access(filePath, R_OK) != 0) {
            SAMPLE_PRT("WARNING: Audio file %s not found or not readable: %s\n", 
                     filePath, strerror(errno));
        } else {
            SAMPLE_PRT("Audio file %s exists and is readable\n", filePath);
            validFiles++;
        }
    }
    
    SAMPLE_PRT("Found %d valid audio files out of %d expected files\n", validFiles, totalFiles);
    return validFiles;
}

/*
 * 初始化音频系统
 */
static HI_S32 InitializeAudioSystem(void)
{
    if (g_audioInitialized) {
        SAMPLE_PRT(">>> Audio system already initialized\n");
        return HI_SUCCESS;
    }
    
    SAMPLE_PRT("Initializing audio system...\n");
    
    // 初始化AAC编解码器
    HI_S32 ret = HI_MPI_AENC_AacInit();
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Failed to initialize AAC encoder, ret=%#x\n", ret);
        return ret;
    }
    
    ret = HI_MPI_ADEC_AacInit();
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Failed to initialize AAC decoder, ret=%#x\n", ret);
        HI_MPI_AENC_AacDeInit(); // 回滚之前的初始化
        return ret;
    }
    
    g_audioInitialized = HI_TRUE;
    SAMPLE_PRT("Audio system initialized successfully\n");
    
    // 验证音频文件
    HI_S32 validFiles = ValidateAudioFiles();
    if (validFiles == 0) {
        SAMPLE_PRT("WARNING: No valid audio files found, audio playback will not work!\n");
    }
    
    return HI_SUCCESS;
}

/*
 * 释放音频系统资源
 */
static HI_VOID UninitializeAudioSystem(void)
{
    if (!g_audioInitialized) {
        SAMPLE_PRT(">>> Audio system not initialized, nothing to uninitialize\n");
        return;
    }
    
    SAMPLE_PRT("Uninitializing audio system...\n");
    
    // 释放AAC编解码器资源
    HI_MPI_AENC_AacDeInit();
    HI_MPI_ADEC_AacDeInit();
    
    g_audioInitialized = HI_FALSE;
    SAMPLE_PRT("Audio system uninitialized\n");
}

/*
 * 音频系统测试
 */
static HI_S32 TestAudioSystem(void)
{
    if (g_audioTestDone) {
        return HI_SUCCESS;
    }
    
    SAMPLE_PRT("Testing audio system with test file...\n");
    
    // 测试播放音频 0 (crosswalk)
    HI_S32 testAudioNum = 0;
    
    // 检查测试音频文件是否存在
    char filePath[128];
    snprintf(filePath, sizeof(filePath), "%s/%d.aac", AUDIO_DIR, testAudioNum);
    
    if (access(filePath, R_OK) != 0) {
        SAMPLE_PRT("Test audio file %s not found or not readable: %s\n", 
                 filePath, strerror(errno));
        return HI_FAILURE;
    }
    
    SAMPLE_PRT("Playing test audio file %s...\n", filePath);
    
    // 调用非阻塞方式播放音频
    HI_S32 ret = SAMPLE_AUDIO_AdecAo(testAudioNum, -1);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Test audio playback failed! ret=%#x\n", ret);
        return ret;
    }
    
    // 让音频有时间播放
    usleep(500000); // 等待0.5秒
    
    SAMPLE_PRT("Audio test complete\n");
    g_audioTestDone = HI_TRUE;
    return HI_SUCCESS;
}

/*
 * 简化版音频播放函数，仅播放指定编号的音频
 * 这个函数不会重新初始化音频系统，假设系统已经初始化
 */
static HI_S32 PlayAudioFile(HI_U32 audioNum)
{
    SAMPLE_PRT(">>> PlayAudioFile called with audioNum=%d\n", audioNum);
    
    if (!g_audioInitialized) {
        SAMPLE_PRT(">>> ERROR: Audio system not initialized, cannot play audio\n");
        return HI_FAILURE;
    }
    
    // 检查音频文件是否存在
    char filePath[128];
    snprintf(filePath, sizeof(filePath), "%s/%d.aac", AUDIO_DIR, audioNum);
    SAMPLE_PRT(">>> Checking file: %s\n", filePath);
    
    if (access(filePath, R_OK) != 0) {
        SAMPLE_PRT(">>> ERROR: Audio file %s not accessible: %s\n", 
                 filePath, strerror(errno));
        return HI_FAILURE;
    }
    
    struct stat st;
    if (stat(filePath, &st) != 0) {
        SAMPLE_PRT(">>> ERROR: Cannot stat file %s: %s\n", filePath, strerror(errno));
        return HI_FAILURE;
    }
    
    if (st.st_size == 0) {
        SAMPLE_PRT(">>> ERROR: Audio file %s has zero size\n", filePath);
        return HI_FAILURE;
    }
    
    SAMPLE_PRT(">>> Audio file %s exists (size: %ld bytes), calling SAMPLE_AUDIO_AdecAo\n", 
             filePath, (long)st.st_size);
    
    // 调用非阻塞方式播放音频
    HI_S32 ret = SAMPLE_AUDIO_AdecAo(audioNum, -1);
    SAMPLE_PRT(">>> SAMPLE_AUDIO_AdecAo returned: %#x (%s)\n", 
             ret, (ret == HI_SUCCESS) ? "SUCCESS" : "FAILURE");
    
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT(">>> ERROR: Failed to play audio file %d.aac, ret=%#x\n", audioNum, ret);
        return ret;
    }
    
    SAMPLE_PRT(">>> Audio file %d.aac playback initiated\n", audioNum);
    return HI_SUCCESS;
    
}

/*
 * 直接在主流程中播放音频，不使用单独线程，但注意控制播放频率
 */
static HI_VOID PlayAudioDirect(const RecogNumInfo resBuf)
{
    SAMPLE_PRT(">>> PlayAudioDirect called, current frame count: %d/%d\n", 
             g_audioFrameCount, AUDIO_FRAME);
    
    // 使用更小的间隔，确保测试时更容易触发音频播放
    if (g_audioFrameCount < AUDIO_FRAME) {
        g_audioFrameCount++;
        return;
    }
    
    // 重置计数器
    g_audioFrameCount = 0;
    
    const RecogNumInfo *item = &resBuf;
    uint32_t score = item->score * MULTIPLE_OF_EXPANSION / SCORE_MAX;
    
    SAMPLE_PRT(">>> Score: %d, threshold: %d, current g_num: %d, new num: %d\n", 
             score, AUDIO_SCORE, g_num, item->num);
    
    // 只有当分数超过阈值时才考虑播放音频
    if (score > AUDIO_SCORE) {
        SAMPLE_PRT(">>> Score exceeds threshold, checking if recognition changed\n");
        
        // 即使识别结果相同，也每隔一段时间重新播放（避免错过播放）
        if (g_num != item->num || g_frameCounter >= 100) {
            HI_S32 oldNum = g_num;
            g_num = item->num;
            
            if (g_num != UNKOWN_WASTE) {
                SAMPLE_PRT(">>> Recognition changed from %d to %d, score=%d, playing audio\n", 
                         oldNum, g_num, score);
                
                // 播放对应的音频文件
                if (PlayAudioFile(g_num) != HI_SUCCESS) {
                    SAMPLE_PRT(">>> WARNING: Failed to play audio for recognition %d\n", g_num);
                }
            } else {
                SAMPLE_PRT(">>> Unknown waste type, not playing audio\n");
            }
        } else {
            SAMPLE_PRT(">>> Recognition unchanged (%d), not playing audio again\n", g_num);
        }
    } else {
        SAMPLE_PRT(">>> Score %d <= threshold %d, not playing audio\n", score, AUDIO_SCORE);
    }
}

/*
 * 加载手部检测和手势分类模型
 * Load hand detect and classify model
 */
HI_S32 Yolo2HandDetectResnetClassifyLoad(uintptr_t* model)
{
    SAMPLE_PRT("Starting model and system initialization\n");
    HI_S32 ret = HI_SUCCESS;

    // 指针赋值，保持与原接口兼容
    *model = 1;

    // 初始化手部检测模型
    ret = HandDetectInit();
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Failed to initialize hand detection model, ret=%#x\n", ret);
        return ret;
    }
    SAMPLE_PRT("Hand detection model initialized successfully\n");

    // 初始化音频系统
    ret = InitializeAudioSystem();
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Failed to initialize audio system, ret=%#x\n", ret);
        HandDetectExit();
        return ret;
    }
    
    // 测试音频系统
    ret = TestAudioSystem();
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("WARNING: Audio system test failed, audio may not work correctly\n");
        // 继续执行，不要因为音频测试失败而终止整个系统
    }

    // 初始化串口
    uartFd = UartOpenInit();
    if (uartFd < 0) {
        SAMPLE_PRT("Warning: UART open failed, serial communication disabled\n");
    } else {
        SAMPLE_PRT("UART opened successfully, fd=%d\n", uartFd);
    }

    // --- 开始: 新增UDP代码 ---
    // 初始化UDP客户端
    ret = InitUdpClient(UDP_SERVER_IP);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Warning: UDP client initialization failed, UDP communication disabled\n");
    } else {
        SAMPLE_PRT("UDP client initialized successfully to %s:5566\n", UDP_SERVER_IP);
    }
    // --- 结束: 新增UDP代码 ---

    /* 初始化光敏传感器 */
    ret = InitLightSensor();
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Warning: Light sensor initialization failed, light detection disabled\n");
    } else {
        SAMPLE_PRT("Light sensor initialized successfully\n");
    }

    // 初始化 ULTRA 监听 socket (非阻塞)
    InitUltraSocket();

    // 初始化其他全局变量
    g_audioFrameCount = 0;
    g_num = -1;
    g_frameCounter = 0;
    g_lastCommand = -1;

    SAMPLE_PRT("System initialization complete\n");
    return HI_SUCCESS;
}

/*
 * 卸载手部检测和手势分类模型
 * Unload hand detect and classify model
 */
HI_S32 Yolo2HandDetectResnetClassifyUnload(uintptr_t model)
{
    SAMPLE_PRT("Starting system cleanup\n");
    
    // 关闭 ULTRA socket
    CloseUltraSocket();

    // 释放音频系统资源
    UninitializeAudioSystem();
    
    // 退出手部检测模型
    HandDetectExit();
    SAMPLE_PRT("Hand detection model unloaded\n");
    
    // 关闭串口
    if (uartFd >= 0) {
        close(uartFd);
        uartFd = -1;
        SAMPLE_PRT("UART closed\n");
    }
    
    // --- 开始: 新增UDP代码 ---
    // 关闭UDP连接
    CloseUdpClient();
    // --- 结束: 新增UDP代码 ---

    /* 关闭光敏传感器 */
    CloseLightSensor();

    SAMPLE_PRT("System cleanup complete\n");
    return HI_SUCCESS;
}

/*
 * 获得最大的手
 * Get the maximum hand
 */
static HI_S32 GetBiggestHandIndex(RectBox boxs[], int detectNum)
{
    HI_S32 handIndex = 0;
    HI_S32 biggestBoxIndex = -1; // 默认值设为-1，表示未找到
    HI_S32 biggestBoxArea = 0;

    if (detectNum <= 0) { // 如果没有检测到物体，直接返回-1
        return -1;
    }

    // 初始化最大手的信息为第一个检测到的手
    biggestBoxIndex = 0;
    biggestBoxArea = (boxs[0].xmax - boxs[0].xmin + 1) * (boxs[0].ymax - boxs[0].ymin + 1);

    for (handIndex = 1; handIndex < detectNum; handIndex++) {
        HI_S32 boxWidth = boxs[handIndex].xmax - boxs[handIndex].xmin + 1;
        HI_S32 boxHeight = boxs[handIndex].ymax - boxs[handIndex].ymin + 1;
        HI_S32 boxArea = boxWidth * boxHeight;
        if (biggestBoxArea < boxArea) {
            biggestBoxArea = boxArea;
            biggestBoxIndex = handIndex;
        }
    }

    // 检查最大手是否有效 (宽度或高度不为1)
    HI_S32 biggestBoxWidth = boxs[biggestBoxIndex].xmax - boxs[biggestBoxIndex].xmin + 1;
    HI_S32 biggestBoxHeight = boxs[biggestBoxIndex].ymax - boxs[biggestBoxIndex].ymin + 1;
    if ((biggestBoxWidth == 1) || (biggestBoxHeight == 1)) {
        biggestBoxIndex = -1;
    }

    return biggestBoxIndex;
}

/*
 * 根据识别结果直接进行日志输出
 * Print recognition result to log
 */
static void HandDetectFlag(const RecogNumInfo resBuf)
{
    HI_CHAR *gestureName = NULL;
    switch (resBuf.num) {
        case 0u: gestureName = "crosswalk"; break;
        case 1u: gestureName = "jiaojing"; break;
        case 2u: gestureName = "left"; break;
        case 3u: gestureName = "right"; break;
        case 4u: gestureName = "shigong"; break;
        case 5u: gestureName = "slow"; break;
        case 6u: gestureName = "sound"; break;
        case 7u: gestureName = "xiansu20"; break;
        case 8u: gestureName = "xiansu80"; break;
        case 9u: gestureName = "car"; break;
        case 10u: gestureName = "greenlight"; break;
        case 11u: gestureName = "stoplight"; break;
        default: gestureName = "others"; break;
    }
    SAMPLE_PRT("----object name----:%s, score: %d\n", gestureName, resBuf.score);
}

// 类别名称数组
char classnamee[12][20] = {
    {"crosswalk"}, {"jiaojing"}, {"left"}, {"right"}, {"shigong"}, {"slow"},
    {"sound"}, {"xiansu20"}, {"xiansu80"}, {"car"}, {"greenlight"}, {"stoplight"},
};

// --- 开始: 新增UDP代码 (修改函数名和内容) ---
/*
 * 直接在主流程中发送命令，支持UART和UDP
 */
static HI_VOID SendCommandDirect(int objClass)
{
    char cmdBuffer[BUFFER_SIZE];
    int currentCommand = -1;

    // 根据识别结果确定当前应该发送的命令
    switch (objClass) {
        case 0:  // 减速标志 (crosswalk) -> 5 (65速度减速)
        case 4:  // 减速标志 (shigong) -> 5 (65速度减速)
        case 5:  // 减速标志 (slow) -> 5 (65速度减速)
        case 7:  // 减速标志 (xiansu20) -> 5 (65速度减速)
            currentCommand = 5;
            break;
        case 2:  // 右转标志 (left, 注意命名，实际上是转向) -> 0 (右转)
        // case 1:  // 左转标志 (jiaojing) -> 1 (左转)
        // case 9:  // 左转标志 (car) -> 1 (左转)
            currentCommand = 1;
            break;
        // case 2:  // 右转标志 (left, 注意命名，实际上是转向) -> 0 (右转)
        case 1:  // 左转标志 (jiaojing) -> 1 (左转)
        case 3:  // 右转标志 (right) -> 0 (右转)
            currentCommand = 0;
            break;
        case 8:  // 全速前进 (xiansu80) -> 3 (80速度前进)
        case 10: // 全速前进 (greenlight) -> 3 (80速度前进)
            currentCommand = 3;
            break;
        case 9:  // 左转标志 (car) -> 1】
        case 11: // 停车标志 (stoplight) -> 2 (停车)
            currentCommand = 2;
            break;
        case 6: // sound，目前没有对应命令，可以根据需求添加
        default: // 其他未匹配的类别
            currentCommand = -1; // 不发送命令或发送默认无效命令
            break;
    }

    // 只有在以下情况发送指令：
    // 1. 命令变化时
    // 2. 或者距离上次发送同一命令超过指定帧数
    if (currentCommand != -1 &&
        (currentCommand != g_lastCommand || g_frameCounter >= COMMAND_INTERVAL)) {

        // 发送格式化命令字符串
        snprintf(cmdBuffer, sizeof(cmdBuffer), "CMD:%d\r\n", currentCommand);
        
        // 通过UART发送
        if (uartFd >= 0) {
            UartSendRead(uartFd, (unsigned char *)cmdBuffer);
            SAMPLE_PRT("UART command sent: CMD:%d\n", currentCommand);
        } else {
            SAMPLE_PRT("UART not available, cannot send command via UART\n");
        }
        
        // 通过UDP发送
        if (g_udpInitialized) {
            SendUdpCommand(currentCommand);
        } else {
            SAMPLE_PRT("UDP not initialized, cannot send command via UDP\n");
        }

        g_lastCommand = currentCommand;
        g_frameCounter = 0;
    }
}
// --- 结束: 新增UDP代码 ---

/*
 * 手部检测和手势分类推理
 * Hand detect and classify calculation
 */
HI_S32 Yolo2HandDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    HI_S32 ret;
    int objNum;
    int num = 0;

    /* 轮询一次 ULTRA 报文，判断是否需要抓图 */
    PollUltraMessage();

    // 帧计数器递增
    g_frameCounter++;

    /* 光敏传感器周期读取 */
    g_lightFrameCnt++;
    if (g_lightFrameCnt >= LIGHT_DETECT_INTERVAL) {
        g_lightFrameCnt = 0;
        float volt = ReadLightVoltage();
        if (volt >= 0) {
            SAMPLE_PRT("[LIGHT] %.2f V\n", volt);
            SendUdpLight(volt);
        }
    }

    // 将输入帧转换为图像格式
    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "hand detect for YUV Frm to Img FAIL, ret=%#x\n", ret);

    // 调用 YOLOv5 模型进行检测
    objNum = HandDetectCal(&img, objs); // Send IMG to the detection net for reasoning

    // 每次处理前清零，确保旧数据不会影响当前帧的绘制和判断
    memset(boxs, 0, sizeof(boxs));
    memset(objBoxs, 0, sizeof(objBoxs));
    memset(remainingBoxs, 0, sizeof(remainingBoxs));
    memset(cnnBoxs, 0, sizeof(cnnBoxs));

    // 处理检测结果，转换坐标
    for (int i = 0; i < objNum; i++) {
        RectBox *box = &objs[i].box;
        RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        SAMPLE_PRT("yolo5_out: {%d, %d, %d, %d} cls:%s, score:%f \n",
                   box->xmin, box->ymin, box->xmax, box->ymax, classnamee[objs[i].cls], objs[i].score);
        boxs[i] = *box;
    }

    // 获取最大物体索引
    int biggestBoxIndex = GetBiggestHandIndex(boxs, objNum);
    SAMPLE_PRT("biggestBoxIndex:%d, objNum:%d\n", biggestBoxIndex, objNum);

    if (biggestBoxIndex >= 0 && biggestBoxIndex < objNum) {
        // 处理识别到的最大物体
        int objClass = objs[biggestBoxIndex].cls;
        
        // --- 开始: 新增UDP代码 (修改函数调用) ---
        // 直接在主流程中发送命令 (同时支持UART和UDP)
        SendCommandDirect(objClass);
        // --- 结束: 新增UDP代码 ---

        // 可视化：绘制检测框
        objBoxs[0] = boxs[biggestBoxIndex];
        MppFrmDrawRects(dstFrm, objBoxs, 1, RGB888_GREEN, DRAW_RETC_THICK); // 目标物体标记为绿色

        num = 0; // 重置计数器
        for (int j = 0; j < objNum; j++) {
            if (j != biggestBoxIndex) {
                remainingBoxs[num++] = boxs[j];
            }
        }
        if (num > 0) { // 如果有其他物体，标记为红色
            MppFrmDrawRects(dstFrm, remainingBoxs, num, RGB888_RED, DRAW_RETC_THICK);
        }

        // 准备音频播放参数
        memset(&recogInfo[0], 0, sizeof(RecogNumInfo));
        recogInfo[0].num = objClass;
        recogInfo[0].score = (int)(objs[biggestBoxIndex].score * SCORE_MAX);

        // 打印识别结果
        HandDetectFlag(recogInfo[0]);

        // 直接在主流程中播放音频，不使用独立线程
        HI_BOOL audioSupported = GetCfgBool("audio_player:support_audio", true);
        SAMPLE_PRT(">>> Audio player support: %s\n", audioSupported ? "TRUE" : "FALSE");
        
        if (audioSupported) {
            PlayAudioDirect(recogInfo[0]);
        } else {
            SAMPLE_PRT(">>> Audio playback disabled by configuration\n");
        }
    }

    /* 若需要抓图，发送当前 YUV420 帧 */
    if (g_needSnapshot) {
        g_needSnapshot = HI_FALSE;
        SendYUV420Frame(&img);
    }

    // 释放资源
    IveImgDestroy(&img);
    
    return 1;
}

/* -------------------- 3861 -> 3561 ULTRA 报文监听配置 -------------------- */
// #define ULTRA_PORT            5568            // 3861 上报障碍信息的端口
// #define PC_SNAPSHOT_IP        "172.20.10.3"  // 修改为实际 PC 的 IP
// #define PC_SNAPSHOT_PORT      6000            // PC 监听图片的端口 (TCP)



// /* 前向声明 (见文件后半部实现) */
// static HI_S32 InitUltraSocket(void);
// static void CloseUltraSocket(void);
// static void PollUltraMessage(void);
// static void SendYUV420Frame(const IVE_IMAGE_S *pImg);

/* 初始化 ULTRA 监听 socket (非阻塞，无需新线程) */
static HI_S32 InitUltraSocket(void)
{
    if (g_ultraSock >= 0) {
        return HI_SUCCESS;
    }

    g_ultraSock = socket(AF_INET, SOCK_DGRAM, 0);
    if (g_ultraSock < 0) {
        SAMPLE_PRT("ULTRA socket create failed: %s\n", strerror(errno));
        return HI_FAILURE;
    }

    // 设置非阻塞
    int flags = fcntl(g_ultraSock, F_GETFL, 0);
    fcntl(g_ultraSock, F_SETFL, flags | O_NONBLOCK);

    struct sockaddr_in addr = {0};
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(ULTRA_PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(g_ultraSock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        SAMPLE_PRT("ULTRA bind failed: %s\n", strerror(errno));
        close(g_ultraSock);
        g_ultraSock = -1;
        return HI_FAILURE;
    }

    SAMPLE_PRT("ULTRA socket ready on port %d (non-blocking)\n", ULTRA_PORT);
    return HI_SUCCESS;
}

static void CloseUltraSocket(void)
{
    if (g_ultraSock >= 0) {
        close(g_ultraSock);
        g_ultraSock = -1;
    }
}

/* 每帧轮询一次 ULTRA 报文 */
static void PollUltraMessage(void)
{
    if (g_ultraSock < 0) {
        return;
    }

    char buf[32];
    struct sockaddr_in from;
    socklen_t fromLen = sizeof(from);
    int n;
    while ((n = recvfrom(g_ultraSock, buf, sizeof(buf) - 1, 0,
                         (struct sockaddr*)&from, &fromLen)) > 0) {
        buf[n] = '\0';
        if (strncmp(buf, "ULTRA,", 6) == 0) {
            float dist = atof(buf + 6);
            SAMPLE_PRT("[ULTRA] %.1f cm\n", dist);
            if (dist > 0 && dist < 30.0f) {
                g_needSnapshot = HI_TRUE;
            }
        }
    }
}

/* 将 IVE_IMAGE_S 的 YUV420 数据通过 TCP 发送到 PC */
static void SendYUV420Frame(const IVE_IMAGE_S *pImg)
{
    if (!pImg || !pImg->au64VirAddr[0]) {
        SAMPLE_PRT("[SNAP] invalid image pointer\n");
        return;
    }

    uint32_t w = pImg->u32Width;
    uint32_t h = pImg->u32Height;

    /* YUV420SP: 两个通道，Y: w*h, UV交错: w*h/2 */
    size_t ySize  = w * h;
    size_t uvSize = ySize / 2;
    size_t total  = ySize + uvSize;

    uint8_t *buf = (uint8_t*)malloc(total);
    if (!buf) {
        SAMPLE_PRT("[SNAP] malloc %zu failed\n", total);
        return;
    }

    uint8_t *dst = buf;
    uint8_t *srcY  = (uint8_t*)((uintptr_t)pImg->au64VirAddr[0]);
    uint8_t *srcUV = (uint8_t*)((uintptr_t)pImg->au64VirAddr[1]);

    /* 拷贝 Y 分量 */
    for (uint32_t r = 0; r < h; r++) {
        memcpy(dst, srcY + r * pImg->au32Stride[0], w);
        dst += w;
    }
    /* 拷贝 UV 交错分量，每行宽度为 w，行数 h/2 */
    for (uint32_t r = 0; r < h / 2; r++) {
        memcpy(dst, srcUV + r * pImg->au32Stride[1], w);
        dst += w;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        SAMPLE_PRT("[SNAP] TCP socket create failed: %s\n", strerror(errno));
        free(buf);
        return;
    }

    struct sockaddr_in pcAddr = {0};
    pcAddr.sin_family = AF_INET;
    pcAddr.sin_port   = htons(PC_SNAPSHOT_PORT);
    inet_pton(AF_INET, PC_SNAPSHOT_IP, &pcAddr.sin_addr);

    if (connect(sock, (struct sockaddr*)&pcAddr, sizeof(pcAddr)) < 0) {
        SAMPLE_PRT("[SNAP] connect PC failed: %s\n", strerror(errno));
        close(sock);
        free(buf);
        return;
    }

    /* 发送简单头部: 'Y420' + width + height (网络序) */
    char header[12] = {'Y','4','2','0', 0};
    *(uint32_t*)(header + 4) = htonl(w);
    *(uint32_t*)(header + 8) = htonl(h);
    send(sock, header, 12, 0);

    size_t sent = 0;
    while (sent < total) {
        ssize_t n = send(sock, buf + sent, total - sent, 0);
        if (n <= 0) break;
        sent += n;
    }
    SAMPLE_PRT("[SNAP] YUV420 %ux%u sent: %zu/%zu bytes\n", w, h, sent, total);

    close(sock);
    free(buf);
}

/* --------- 光敏传感器全局变量 */
// static int g_lightAdcFd   = -1;   // ADC 文件描述符
// static int g_lightFrameCnt = 0;   // 帧计数器（光照）

/* --------- 光敏传感器函数 --------- */
static HI_S32 InitLightSensor(void)
{
    if (g_lightAdcFd >= 0) return HI_SUCCESS;
    g_lightAdcFd = open(LIGHT_SENSOR_DEV, O_RDONLY);
    if (g_lightAdcFd < 0) {
        SAMPLE_PRT("[LIGHT] open %s failed: %s\n", LIGHT_SENSOR_DEV, strerror(errno));
        return HI_FAILURE;
    }
    SAMPLE_PRT("[LIGHT] sensor opened: %s (fd=%d)\n", LIGHT_SENSOR_DEV, g_lightAdcFd);
    return HI_SUCCESS;
}

static void CloseLightSensor(void)
{
    if (g_lightAdcFd >= 0) {
        close(g_lightAdcFd);
        g_lightAdcFd = -1;
    }
}

static float ReadLightVoltage(void)
{
    if (g_lightAdcFd < 0) return -1.0f;
    char buf[8] = {0};
    lseek(g_lightAdcFd, 0, SEEK_SET);
    int ret = read(g_lightAdcFd, buf, sizeof(buf) - 1);
    if (ret <= 0) {
        return -1.0f;
    }
    int raw = atoi(buf);
    return (raw * 3.3f) / 1024.0f;  /* 10-bit ADC -> 电压 */
}

/* 发送光照强度到 3861 */
static void SendUdpLight(float voltage)
{
    if (!g_udpInitialized || g_udpSocket < 0) {
        return;
    }
    char buf[32];
    snprintf(buf, sizeof(buf), "LIGHT:%.2f\r\n", voltage);
    sendto(g_udpSocket, buf, strlen(buf), 0,
           (struct sockaddr*)&g_serverAddr, sizeof(g_serverAddr));
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */