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
#include "sdk.h"
#include "jeep_car/CarUtil.h"
#include "jeep_car/CarAV.h"
#include "rtsp_lib/rtsp_demo.h"
#include "rtsp_lib/rtsp_push_client.h"
#include "jeep_car/CarButton.h"
#include "jeep_car/app_callbacks.h"
#include "jeep_car/CarTimer.h"
#include "mp4_lib/mp4v2.h"
#include "jeep_car/CarAudio.h"
#include "jeep_car/CarUart.h"
#define AS_CLIENT   // 摄像头作为客户端(主动推流)
// #define AS_SERVER   // 摄像头作为服务器
#define STREAM_PATH "/CarVideo/stream"
// #define SERVER_IP   "192.168.1.66"
#define SERVER_IP   "192.140.166.104" // 公网IP
// #define SERVER_IP   "192.168.1.100" // Ubuntu IP
#define SERVER_PORT 554

rtsp_demo_handle g_rtsplive;       // RTSP服务器全局管理句柄
rtsp_session_handle session;       // RTSP服务器会话管理句柄
RTSP_PushClient* g_rtsp_pc = NULL; // 全局推流管理
rtsp_session_c*  g_rtsp_ss = NULL; // 全局推流会话管理
// 全局变量，控制录制状态
HI_BOOL g_bRecordingEnabled = HI_FALSE;  // 是否允许录制
HI_BOOL g_bIsRecording = HI_FALSE;       // 是否正在录制
MP4FileHandle g_hMP4File = NULL;         // 当前MP4文件句柄
MP4TrackId g_videoTrack = 0;             // 当前视频轨道ID

static GPIOButton btn1, btn2;// 全局按键对象，线程／主函数都能访问
pthread_t Button_tid;

// 按键检测线程函数
static void* key_thread(void *arg) 
{
    // 1.构造 pollfd 数组，包含两个要监视的文件描述符
    struct pollfd fds[2] = {
        { .fd = GPIOButton_Fd(&btn1), .events = POLLPRI },
        { .fd = GPIOButton_Fd(&btn2), .events = POLLPRI },
    };
    // 2.无限循环，等待GPIO中断事件
    //while (1)
    while (!g_Quit)
    {
        /* poll(fds, nfds, timeout_ms)
          - fds:  要监视的描述符数组
          - nfds: 数组长度(这里是2)
          - timeout: -1 表示无限阻塞，直到有事件或收到信号 */
        int ret = poll(fds, 2, -1);
        // 3.poll 返回 >0 表示有描述符就绪
        if (ret > 0)
        {
            if (fds[0].revents & POLLPRI)
                GPIOButton_HandleEvent(&btn1);
            if (fds[1].revents & POLLPRI)
                GPIOButton_HandleEvent(&btn2);
        }
    }
    printf("Key thread Exit.\n");
    // 线程函数理论上永不返回
    return NULL;
}

int main(void)
{

    /* Init start*/
    int ret = 0;
    sdk_init();
    init_log();
    // 初始化按键F1 F2对象(双边沿触发)
    GPIOButton_Init(&btn1, F1, "both", 50, 1000);
    GPIOButton_Init(&btn2, F2, "both", 50, 1000);
    // 注册按键的回调函数
    Button_Callback_Register(&btn1);
    Button_Callback_Register(&btn2);
    // 注册程序退出处理函数
    InitTimeZone();          // 初始化时区
    atexit(CleanupRecording);// 当进程被正常终止时，系统会自动调用这里注册的CleanupRecording执行
    // 初始化串口
    CarUartFd = UartOpenInit();
    if (CarUartFd < 0) printf("uart1 open failed\r\n");
    else printf("uart1 open successed\r\n");
    // 初始化网络
    NetWork_Init();          // 一直等待直至连接上网络
    // 创建1s定时器
    int second = 0;
    HighPrecisionTimer *timer = create_one_second_timer(timer_1s_callback, &second);
    if (!timer) {
        printf("Failed to create timer\n");
    }
    // 连接MQTT BROKER
    MQTT_Init();
    audio_pipe_init();
    /* Init end*/

    /* code start */
    EPT("Log init success\n");
    system("cd /sys/class/gpio/;echo 55 > export;echo out > gpio55/direction;echo 1 > gpio55/value");//MIPI为GPIO55，开启液晶屏背光
    // // g_rtsplive = create_rtsp_demo(554);//554端口创建rtspserver(创建RTSP Demo结构体,绑定socket的IP和端口,放入RTSP Demo结构体)
    // // session = create_rtsp_session(g_rtsplive,"/carVideo");// 创建rtsp会话 rtsp://[IP]/carVideo
    // // manCreate_RTPconnection(g_rtsplive,session);          // 人工创建RTP接收端,直接向接收端发送
    g_rtsp_pc = Create_Rtsp_Pc();                      // 创建全局推流管理句柄
    g_rtsp_ss = create_rtsp_session_c(g_rtsp_pc,STREAM_PATH,SERVER_IP,SERVER_PORT);
    rtsp_push_client_run(g_rtsp_pc);                   // 运行推流状态机
    ret = pthread_create(&Button_tid, NULL, key_thread, NULL);
    if (ret) {
        perror("[ERROR]pthread_create");
        return -1;
    }
    pthread_detach(Button_tid);// 不需要join,主线程结束时进程退出
    Car_main();
    /* code end */
    
    /* Code Exit */
    close_log();                // 在程序结束时关闭日志
    high_precision_timer_destroy(timer); // 销毁定时器
    clear_Audio_Resource(1,SAMPLE_AUDIO_INNER_AI_DEV,1);
    Audio_DeInit();
    destroy_audio_pipe();
    sdk_exit();
    printf("sdk exit success\n");
    return ret;
    /* Code Exit */
}