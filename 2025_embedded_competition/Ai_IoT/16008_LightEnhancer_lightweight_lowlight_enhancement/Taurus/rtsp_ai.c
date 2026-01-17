#include <pthread.h>
#include <signal.h>
#include <sys/types.h>
#include "rtsp_ai.h"
#include "venc_ai.h"
#include "hi_type.h"
#include "ringfifo.h"
#include "rtspservice.h"
#include "rtputils.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <sys/ioctl.h>


#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */


int g_s32MainFd;
pthread_t g_hRtspWaitThreadHandle;
extern int g_s32Quit;
static struct timespec ts = {1, 0};
char SERVER_RTSP_IP[INET_ADDRSTRLEN] = "192.168.200.200";   // 本机默认局域网地址，通过网线连接

// 获取指定网络接口（比如wlan0）的ip地址
static int get_ip_address(const char* interface, char* ip_address, size_t ip_address_len) {
    int sock;
    struct ifreq ifr;
    struct sockaddr_in* ip;

    // 创建套接字
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket failed");
        return -1;
    }

    // 设置接口名称
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, interface, IFNAMSIZ - 1);

    // 获取IP地址
    if (ioctl(sock, SIOCGIFADDR, &ifr) < 0) {
        close(sock);
        return -1; // 如果没有获取到IP地址，返回-1
    }

    // 提取IP地址
    ip = (struct sockaddr_in*)&ifr.ifr_addr;
    if (inet_ntop(AF_INET, &ip->sin_addr, ip_address, ip_address_len) == NULL) {
        close(sock);
        return -1;
    }

    close(sock);
    return 0;
}

void* RTSPWaitThread()
{
    while (!g_s32Quit) {
        nanosleep(&ts, NULL);
        EventLoop(g_s32MainFd);
    }
}

int RTSPInit()
{
    // 下面被注释的while循环代码是在等待wlan0，即wifi的连接。
    // 这段代码确实可以在连上wifi后获取到正确的ip地址，本来是为了让本程序开机自启动和wifi开机自启动搭配上，
    // 但不知是wifi信号差还是什么原因，连接上后无法在VLC（一个读取网络视频流的软件）上看到视频，但串口打印的信息表明程序是在往后运行的。
    // 此问题尚未被解决
    // while(HI_TRUE){
    //     if (get_ip_address("wlan0", SERVER_RTSP_IP, sizeof(SERVER_RTSP_IP)) == 0) {
    //         printf("IP Address of %s: %s\n", "wlan0", SERVER_RTSP_IP);
    //         printf("Network connection established. Continuing with the program...\n");
    //         break;
    //     } else {
    //         printf("No IP address found on %s. Retrying...\n", "wlan0");
    //         sleep(1); // 等待一段时间后重试
    //     }
    // }
    ringmalloc(256*1024);
    PrefsInit();
    signal(SIGINT, IntHandl);
    g_s32MainFd = tcp_listen(SERVER_RTSP_PORT_DEFAULT);
    if (ScheduleInit() == ERR_FATAL) {  // 这里藏了一个线程
        fprintf(stderr,"Fatal: Can't start scheduler %s, %i \nServer is aborting.\n", __FILE__, __LINE__);
        return 0;
    }
    RTP_port_pool_init(RTP_DEFAULT_PORT);
    VENC_H265_H264();
    pthread_create(&g_hRtspWaitThreadHandle, NULL, RTSPWaitThread, NULL);

    return HI_SUCCESS;
}

int RTSPDeInit()
{
    int s32Ret;
    g_s32Quit = 1;
    s32Ret = pthread_join(g_hRtspWaitThreadHandle, NULL);
    s32Ret = StopVenc();
    // sleep(2);
    ringfree();
    return s32Ret;
}


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
