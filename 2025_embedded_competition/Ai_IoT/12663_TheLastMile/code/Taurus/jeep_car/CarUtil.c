#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "CarUtil.h"
#include "hi_mipi_tx.h"
#include "sample_comm_ive.h"
#include <sys/prctl.h>

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

FILE *eptfile = NULL;
static pthread_t g_VencPid;
HI_BOOL         g_Quit         = HI_FALSE;                 // 控制整个程序的退出
pthread_mutex_t g_exit_mutex   = PTHREAD_MUTEX_INITIALIZER;// 互斥锁 + 条件变量
pthread_cond_t  g_exit_cond    = PTHREAD_COND_INITIALIZER;
HI_BOOL         g_yolo_on      = HI_FALSE;                 // 是否开启目标检测
int             g_fps          = 0;                        // 视频帧率统计
int             g_detect_1s    = 0;                        // 1s内检测到的目标次数
HI_BOOL         g_audio_send   = HI_FALSE;                 // 是否开启音频传输
sem_t           g_audio_sem;                               // 开启音频的信号量
int             CarUartFd      = 0;                        // 串口的文件描述符
HI_BOOL         g_audio_recv   = HI_FALSE;                 // 是否接收远端音频
sem_t           g_audioRecv_sem;                           // 开启接收音频的信号量
int             g_audioSend_Port=0;                        // 音频RTP发送端口
// 初始化日志系统
void init_log() 
{
    eptfile = fopen(EPT_FILE, "w");     // 更改为"w"，每次打开文件时清空文件
    if (!eptfile) 
    {
        printf("Failed to open ept file");
        exit(1);
    }
}

// 关闭日志系统
void close_log() 
{
    if (eptfile) 
    {
        fclose(eptfile);
        eptfile = NULL;
    }
}

int check_internet_connection()
{
    int result;
    // 执行 ping 命令，检查百度的可达性
    result = system("ping -c 2 www.baidu.com");

    if (result == 0) 
    {
        printf("Internet connect success\n");
        return 1;  // 网络连接成功
    } 
    else 
    {
        printf("Internet connect failed\n");
        return 0;  // 网络连接失败
    }
}

int NetWork_Init()
{
    int return_value;

    // EPT("Wait for wifi driver init\n");
    // printf("Wait for wifi driver init\n");
    // sleep(15);
    
    // return_value = system("cd /etc/Wireless && ./init_sta.sh");
    // if (return_value != 0) 
    // {
    //     printf("Error executing script\n");
    //     EPT("Error executing script\n");
    //     return 1;
    // }

    while(1)
    {
    	if (check_internet_connection()) 
        {
            EPT("Network connect success\n");
            printf("Network connect success\n");
            break;      // 连接成功后的处理
        }
        else {
            sleep(1);   // 等待一秒再次检查
            printf("Waiting for Network connect...\n");
            EPT("Waiting for Network connect...\n");
        }
    }
    return 0;
}



#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */