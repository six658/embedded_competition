#include "wifi_task.h"

enum WifiState
{
    LINK_WITH_WIFI,
    LINK_WITH_HOTSPOT
};

enum WifiState wifi_link_state = LINK_WITH_HOTSPOT;
char link_state_change = 1;
char connect_finish = 0;
void OnButtonPressed2(char *arg)
{
    (void)arg;
    if (!connect_finish)
    {
        if (wifi_link_state == LINK_WITH_HOTSPOT)
        {
            wifi_link_state = LINK_WITH_WIFI;
        }
        else
        {
            wifi_link_state = LINK_WITH_HOTSPOT;
        }
        link_state_change = 1;
    }
}

static void WifiTask(void)
{
    // int netId = -1;
    // while (1)
    // {
    //     if (link_state_change)
    //     {
    //         if (wifi_link_state == LINK_WITH_HOTSPOT)
    //         {
    //             DisconnectWithHotspot(netId);

    //             WifiErrorCode errCode;
    //             HotspotConfig config = {0};

    //             // 设置AP的配置参数 set configuration parameters for AP
    //             strcpy(config.ssid, "HiSpark-AP");       // AP :HiSpark-AP
    //             strcpy(config.preSharedKey, "12345678"); // Password：12345678
    //             config.securityType = WIFI_SEC_TYPE_PSK;
    //             config.band = HOTSPOT_BAND_TYPE_2G;
    //             config.channelNum = 7; /* 通道7 Channel 7 */

    //             osDelay(10); /* 10 = 100ms */

    //             printf("starting AP ...\r\n");
    //             errCode = StartHotspot(&config);
    //             printf("StartHotspot: %d\r\n", errCode);

    //             OledFillScreen(0);
    //             OledShowString(1, 1, "Start to connect to network !!!", 1);
    //             OledShowString(1, 6, "HOTSPOT MODE", 1);
    //         }
    //         else
    //         {
    //             printf("stop AP ...\r\n");
    //             StopHotspot(); // 关闭热点
    //             osDelay(10);   /* 10 = 100ms */

    //             OledFillScreen(0);
    //             OledShowString(1, 1, "Start to connect to network !!!", 1);
    //             OledShowString(1, 6, "WIFI MODE", 1);

    //             // setup your AP params
    //             WifiDeviceConfig apConfig = {0};
    //             strcpy(apConfig.ssid, "H");                // 设置wifi ssid "h" Set wifi ssid
    //             strcpy(apConfig.preSharedKey, "12345678"); // 设置wifi 密码 "12345678" Set wifi password
    //             apConfig.securityType = WIFI_SEC_TYPE_PSK;

    //             netId = ConnectToHotspot(&apConfig);
    //             break;
    //         }

    //         link_state_change = 0;
    //     }
    //     if (g_joinedStations > 0)
    //     {
    //         break;
    //     }
    //     osDelay(10); /* 10 = 100ms */
    // }

CONNETC_WIFI:
    OledFillScreen(0);
    OledShowString(1, 1, "Start to connect to network !!!", 1);
    OledShowString(1, 6, "WIFI MODE", 1);

    // setup your AP params
    WifiDeviceConfig apConfig = {0};
    strcpy(apConfig.ssid, "H");                // 设置wifi ssid "h" Set wifi ssid
    strcpy(apConfig.preSharedKey, "12345678"); // 设置wifi 密码 "12345678" Set wifi password
    apConfig.securityType = WIFI_SEC_TYPE_PSK;

    int netId = ConnectToHotspot(&apConfig);

    connect_finish = 1; // 状态连接完成

    OledFillScreen(0);
    OledShowString(1, 1, "Start UDP !!!", 1);
    // if (wifi_link_state == LINK_WITH_WIFI)
    // {
    OledShowString(1, 6, "WIFI MODE", 1);
    UDPTransport(LINK_WITH_WIFI);
    // }
    // else
    // {
    //     OledShowString(1, 6, "HOTSPOT MODE", 1);
    //     UDPTransport(LINK_WITH_HOTSPOT);
    // }
}

void WifiDemo(void)
{
    osThreadAttr_t attr;

    attr.name = "WifiTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 10240; // 任务栈10240, stack size 10240
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)WifiTask, NULL, &attr) == NULL)
    {
        printf("[WifiDemo] Falied to create WifiTask!\n");
    }
}