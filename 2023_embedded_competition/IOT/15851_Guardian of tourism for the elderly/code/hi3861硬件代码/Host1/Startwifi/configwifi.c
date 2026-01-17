#include <stdio.h>
#include <unistd.h>

#include "hi_wifi_api.h"
#include "lwip/ip_addr.h"
#include "lwip/netifapi.h"
#include "lwip/sockets.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "cJSON.h"
#include "wifi_hotspot.h"
#define PWM_DUTY_50 (50)
#define PWM_FREQ_4K (4000)
#define IOT_PWM_PORT_PWM0 0
#define BUZZER_WORK_TIME 5

static volatile int g_hotspotStarted = 0;//表示hi3861的wifi—ap模式的状态，1：打开；0：关闭 
static volatile int g_joinedStations = 0;//表示hi3861的wifi热点的站点数
static struct netif *g_lwip_netif = NULL;

char recvline[1024];
char slave[50];
char name[50];
void udp_thread(void)
{
    int ret;
    struct sockaddr_in servaddr;//指定需要连接的服务器的地址和端口号
    cJSON *recvjson;

    int sockfd = socket(PF_INET, SOCK_DGRAM, 0);//创建一个套接字
 
    //服务器 ip port
    bzero(&servaddr, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(50002);

    bind(sockfd, (struct sockaddr *)&servaddr, sizeof(servaddr));//将一个本地地址和端口号与指定的套接字文件描述符sockfd绑定在一起，表示该地址和端口号可以被用于和该套接字通讯。

    while(1)
    {
        struct sockaddr_in addrClient;
        int sizeClientAddr = sizeof(struct sockaddr_in);

        memset(recvline, sizeof(recvline), 0);//将一段内存空间的所有字节设置为指定的值
        ret = recvfrom(sockfd, recvline, 1024, 0, (struct sockaddr*)&addrClient,(socklen_t*)&sizeClientAddr);//套接字编程 接受数据
        
        if(ret>0)
        {
            char *pClientIP =inet_ntoa(addrClient.sin_addr);//将发送udp的发送端的ip地址转化为字符串
 
            printf("%s-%d(%d) says:%s\n",pClientIP,ntohs(addrClient.sin_port),addrClient.sin_port, recvline);

            //进行json解析
            recvjson = cJSON_Parse(recvline);

            printf("slave: %s\r\n", cJSON_GetObjectItem(recvjson, "slave")->valuestring);
            printf("name : %s\r\n", cJSON_GetObjectItem(recvjson, "name")->valuestring);
            
            memset(slave, sizeof(slave), 0);
            memset(name, sizeof(name), 0);

            strcpy(slave, cJSON_GetObjectItem(recvjson, "slave")->valuestring);
            strcpy(name, cJSON_GetObjectItem(recvjson, "name")->valuestring);

            cJSON_Delete(recvjson);
		}
		//sendto(sockfd, recvline, ret, 0, (struct sockaddr *)&addrClient, sizeClientAddr);
    }
}
static void OnHotspotStaLeave(StationInfo* info)//回调函数，WiFi事件2：有站点离开hi3861的WiFi热点
{
    g_joinedStations--;
    printf("-OnHotspotStaLeave: active stations = %d.\r\n", g_joinedStations);
    IoTPwmStart(IOT_PWM_PORT_PWM0,PWM_DUTY_50,PWM_FREQ_4K);
     printf("蜂鸣器开始工作\n");
    sleep(BUZZER_WORK_TIME);
    hi_pwm_stop(IOT_PWM_PORT_PWM0);
    printf("蜂鸣器停止工作\n");

}
static void OnHotspotStaJoin(StationInfo* info) //回调函数，WiFi事件1：有站点接入hi3861的wifi热点
{
    g_joinedStations++;
    printf("+OnHotspotStaJoin: active stations = %d.\r\n", g_joinedStations);
}

WifiEvent g_defaultWifiEventListener = { //wifi事件的监听器
    .OnHotspotStaJoin = OnHotspotStaJoin,//将函数地址赋值给结构体的对应的成员变量
    .OnHotspotStaLeave = OnHotspotStaLeave,//在处理WiFi事件的时候就可以调用这些函数来实现对应的功能
    };

int wifi_start_softap(void)
{   
    WifiErrorCode errCode = WIFI_SUCCESS;
 
    errCode = RegisterWifiEvent(&g_defaultWifiEventListener); 

    int ret;
    errno_t rc; //用于存储 memcpy_s 函数的返回值
    char ifname[WIFI_IFNAME_MAX_SIZE + 1] = {0};//存储 Wi-Fi 网卡设备的名字
    int len = sizeof(ifname);
    hi_wifi_softap_config hapd_conf = {0};
    ip4_addr_t st_gw;
    ip4_addr_t st_ipaddr;
    ip4_addr_t st_netmask;

    rc = memcpy_s(hapd_conf.ssid, HI_WIFI_MAX_SSID_LEN + 1, "host", 11); /* 9:ssid length */
    if (rc != EOK) {
        return -1;
    }

    hapd_conf.authmode = WIFI_SEC_TYPE_PSK;
    rc = memcpy_s(hapd_conf.key, HI_WIFI_MAX_KEY_LEN + 1, "12345678", 9);
    if (rc != EOK) {
        return -1;
    }
    hapd_conf.channel_num = 1;

    ret = hi_wifi_softap_start(&hapd_conf, ifname, &len);
    if (ret != HISI_OK) {
        printf("hi_wifi_softap_start\n");
        return -1;
    }

    /* acquire netif for IP operation */
    g_lwip_netif = netifapi_netif_find(ifname);
    if (g_lwip_netif == NULL) {
        printf("%s: get netif failed\n", __FUNCTION__);
        return -1;
    }

    IP4_ADDR(&st_gw, 192, 168, 10, 1);          /* input your IP for example: 192.168.1.1 */
    IP4_ADDR(&st_ipaddr, 192, 168, 10, 1);      /* input your netmask for example: 192.168.1.1 */
    IP4_ADDR(&st_netmask, 255, 255, 255, 0);     /* input your gateway for example: 255.255.255.0 */
    netifapi_netif_set_addr(g_lwip_netif, &st_ipaddr, &st_netmask, &st_gw);

    netifapi_dhcps_start(g_lwip_netif, 0, 0);//启动dhcp服务器，自动分配ip地址

    udp_thread();//创建一个udp的线程，通过监听该socket，等其他设备的udp数据包再调用其他处理函数

    return 0;

}



 
void wifi_config_thread(void)
{
    
    printf("主机WiFi已开启\r\n");
    wifi_start_softap();

    osThreadExit();
    return NULL;
}