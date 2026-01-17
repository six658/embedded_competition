#include <stdio.h>
#include <hi_types_base.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include <unistd.h>
#include "hi_wifi_api.h"
//#include "wifi_sta.h"
#include "lwip/ip_addr.h"
#include "lwip/netifapi.h"

#include "lwip/sockets.h"

#define APP_INIT_VAP_NUM    2
#define APP_INIT_USR_NUM    2
//蜂鸣器参数配置

#define IOT_PWM_PORT_PWM0 0
#define PWM_DUTY_50 (50)
#define PWM_FREQ_4K (4000)
#define BUZZER_WORK_TIME 5

hi_wifi_event hisi_event_external;
extern float Rssidistance;
static struct netif *g_lwip_netif = NULL;
osMutexId_t mutex1;
float Rssidistance = 0.0;
volatile int startudp = 0;

float customPow(float base, float exponent) {
    float result = 1.0;
    int i;

    if (exponent >= 0) {
        for (i = 0; i < exponent; i++) {
            result *= base;
        }
    } else {
        for (i = 0; i > exponent; i--) {
            result /= base;
        }
    }

    return result;
}

float convertRSSIToDistance(int rssi) {
    float distance;
    float n = 2.0; // 路径损耗指数，具体数值需要根据实际环境进行调整

    distance = customPow(10.0f, ((float)-50 - (float)rssi) / (10.0f * n));

    return distance;
}
/* clear netif's ip, gateway and netmask */
void hi_sta_reset_addr(struct netif *pst_lwip_netif)
{
    ip4_addr_t st_gw;
    ip4_addr_t st_ipaddr;
    ip4_addr_t st_netmask;
    printf("%s %d \r\n", __FILE__, __LINE__);
    if (pst_lwip_netif == NULL) {
        printf("hisi_reset_addr::Null param of netdev\r\n");
        return;
    }

    IP4_ADDR(&st_gw, 0, 0, 0, 0);
    IP4_ADDR(&st_ipaddr, 0, 0, 0, 0);
    IP4_ADDR(&st_netmask, 0, 0, 0, 0);

    netifapi_netif_set_addr(pst_lwip_netif, &st_ipaddr, &st_netmask, &st_gw);
}

void wifi_wpa_event_cb(const hi_wifi_event *hisi_event)
{
    if (hisi_event == NULL)
        return;
    memcpy(&hisi_event_external, hisi_event, sizeof(hi_wifi_event));
    switch (hisi_event->event) {
        case HI_WIFI_EVT_SCAN_DONE:
            printf("WiFi: Scan results available\n");
            break;
        case HI_WIFI_EVT_CONNECTED:
            printf("WiFi: Connected\n");
            netifapi_dhcp_start(g_lwip_netif);
            osStatus_t mutex1_status;
            mutex1_status = osMutexAcquire(mutex1, osWaitForever);
            if(mutex1_status == osOK) {
                startudp = 1;
                printf("连接WiFi成功,startudp为1\n");
                if(hi_wifi_sta_set_reconnect_policy(1, 10, 30, 65535)==HISI_OK)
                {
                    printf("设置重连策略成功！\n");
                }
                else
                {
                    printf("设置重连策略失败\n");
                }
                
            }
            osMutexRelease(mutex1);
            break;
        case HI_WIFI_EVT_DISCONNECTED:
            
            printf("WiFi: Disconnected\n");
            reconnectWiFi();
            netifapi_dhcp_stop(g_lwip_netif);
            hi_sta_reset_addr(g_lwip_netif);
            break;
        case HI_WIFI_EVT_WPS_TIMEOUT:
            printf("WiFi: wps is timeout\n");
            break;
        default:
            break;
    }
}


void reconnectWiFi() {
    int retry_count = 0;
    bool connected = false;
    bool buzzer_active = false;

    while (retry_count < 10) {
        if (hisi_event_external.event == HI_WIFI_EVT_CONNECTED) {
            printf("重连成功！\n");
            connected = true;
            break;
        }

        if (retry_count == 0) {
            IoTPwmStart(IOT_PWM_PORT_PWM0,PWM_DUTY_50,PWM_FREQ_4K);
            buzzer_active = true;
            printf("蜂鸣器开始工作\n");

            // 启动定时器，定时停止蜂鸣器工作
            sleep(BUZZER_WORK_TIME);
            hi_pwm_stop(IOT_PWM_PORT_PWM0);
            printf("蜂鸣器停止工作\n");
            buzzer_active = false;
        }
        
        usleep(1000 * 1000); // 暂停1秒钟
        retry_count++;
    }

    if (!connected) {
        printf("重连失败，尝试次数达到上限\n");
    }
}


int hi_wifi_start_connect(char *ssid, int ssid_len, char *passwd, int passwd_len)
{
    int ret;
    errno_t rc;
    hi_wifi_assoc_request assoc_req = {0};

    /* copy SSID to assoc_req */
    //热点名称
    rc = memcpy_s(assoc_req.ssid, HI_WIFI_MAX_SSID_LEN + 1, ssid, ssid_len); /* 9:ssid length */
    if (rc != EOK) {
        printf("%s %d \r\n", __FILE__, __LINE__);
        return -1;
    }

    /*
     * OPEN mode
     * for WPA2-PSK mode:
     * set assoc_req.auth as HI_WIFI_SECURITY_WPA2PSK,
     * then memcpy(assoc_req.key, "12345678", 8).
     */
    //热点加密方式
    assoc_req.auth = HI_WIFI_SECURITY_WPA2PSK;

    /* 热点密码 */
    memcpy(assoc_req.key, passwd, passwd_len);


    ret = hi_wifi_sta_connect(&assoc_req);
    if (ret != HISI_OK) {
        printf("%s %d \r\n", __FILE__, __LINE__);
        return -1;
    }
    printf("%s %d \r\n", __FILE__, __LINE__);
    return 0;
}

void sta_demo(char *ssid, int ssid_len, char *passwd, int passwd_len)
{
    int ret;
    char ifname[WIFI_IFNAME_MAX_SIZE + 1] = {0};
    int len = sizeof(ifname);

    const unsigned char wifi_vap_res_num = APP_INIT_VAP_NUM;
    const unsigned char wifi_user_res_num = APP_INIT_USR_NUM;

    printf("%s %d \r\n", __FILE__, __LINE__);

    //wifi模块初始化，刚刚我们推出了AP模式。需要重新初始化
    ret = hi_wifi_init(wifi_vap_res_num, wifi_user_res_num);
    if (ret != HISI_OK) {
        printf("%s %d \r\n", __FILE__, __LINE__);
        //return -1;
    }

    //启动STA模式
    ret = hi_wifi_sta_start(ifname, &len);
    if (ret != HISI_OK) {
        printf("%s %d \r\n", __FILE__, __LINE__);
        return;
    }

    /* 注册wifi事件回调函数，如果成功连接上热点，会有打印信息
     */
    ret = hi_wifi_register_event_callback(wifi_wpa_event_cb);
    if (ret != HISI_OK) {
        printf("register wifi event callback failed\n");
    }

    /* acquire netif for IP operation */
    g_lwip_netif = netifapi_netif_find(ifname);
    if (g_lwip_netif == NULL) {
        printf("%s: get netif failed\n", __FUNCTION__);
        return ;
    }

    /* 开始进行热点连接 */
    ret = hi_wifi_start_connect(ssid, ssid_len, passwd, passwd_len);
    if (ret != 0) {
        printf("%s %d \r\n", __FILE__, __LINE__);
        return ;
    }


    return;

}
void InitMutex1(void)
{
    // 创建并初始化互斥锁
    const osMutexAttr_t mutex_attr = {
        "Mutex1",                // 互斥锁名称
        osMutexPrioInherit,     // 互斥锁的优先级继承属性，使用默认值
        NULL                    // 互斥锁的内存池指针，使用默认值
    };
    
    mutex1 = osMutexNew(&mutex_attr);  // 创建互斥锁
    
    if (mutex1 == NULL) {
        // 互斥锁创建失败，处理错误情况
        printf("Error: Failed to create mutex.\n");
    }
}


void start_sta_connect(char *ssid, int ssid_len, char *passwd, int passwd_len)

{   
    InitMutex1();
    sta_demo(ssid, ssid_len, passwd, passwd_len);

    
}
