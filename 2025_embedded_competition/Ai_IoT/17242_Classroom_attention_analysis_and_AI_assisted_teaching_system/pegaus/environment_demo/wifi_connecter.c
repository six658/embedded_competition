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

#include "wifi_connecter.h"
#include "wifi_device.h"
#include "cmsis_os2.h"
#include "lwip/netifapi.h"
#include "lwip/api_shell.h"
#include "iot_config.h"
#include "iot_log.h"
#include <hi_task.h>

#define OS_SLEEP_10MS (10)
#define OS_SLEEP_100MS (100)
#define OS_SLEEP_1000MS (1000)

static volatile int g_connected = 0;
static struct netif* g_iface = NULL;

static void PrintLinkedInfo(const WifiLinkedInfo* info)
{
    if (!info) return;

    static char macAddress[32] = {0};
    unsigned char* mac = info->bssid;
    if (snprintf_s(macAddress, sizeof(macAddress) + 1, sizeof(macAddress), "%02X:%02X:%02X:%02X:%02X:%02X",
        mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]) < 0) {
            return;
    }
    printf("Connected to WiFi: %s\r\n", macAddress);
}

static void OnWifiConnectionChanged(int state, const WifiLinkedInfo* info)
{
    if (!info) return;

    printf("WiFi connection state changed: %d\r\n", state);
    PrintLinkedInfo(info);

    if (state == WIFI_STATE_AVALIABLE) {
        g_connected = 1;
        printf("WiFi connected successfully!\r\n");
    } else {
        g_connected = 0;
        printf("WiFi disconnected!\r\n");
    }
}

static void OnWifiScanStateChanged(int state, int size)
{
    printf("WiFi scan state: %X, size: %d\r\n", state, size);
}

static WifiEvent g_defaultWifiEventListener = {
    .OnWifiConnectionChanged = OnWifiConnectionChanged,
    .OnWifiScanStateChanged = OnWifiScanStateChanged
};

int ConnectToHotspot(const WifiDeviceConfig* apConfig)
{
    WifiErrorCode errCode;
    int netId = -1;

    printf("Starting WiFi connection...\r\n");

    errCode = RegisterWifiEvent(&g_defaultWifiEventListener);
    printf("RegisterWifiEvent: %d\r\n", errCode);

    errCode = EnableWifi();
    printf("EnableWifi: %d\r\n", errCode);

    errCode = AddDeviceConfig(apConfig, &netId);
    printf("AddDeviceConfig: %d\r\n", errCode);

    g_connected = 0;
    errCode = ConnectTo(netId);
    printf("ConnectTo(%d): %d\r\n", netId, errCode);

    // 等待连接成功
    int timeout = 300; // 30秒超时
    while (!g_connected && timeout > 0) {
        osDelay(OS_SLEEP_100MS);
        timeout--;
    }

    if (!g_connected) {
        printf("WiFi connection timeout!\r\n");
        return -1;
    }

    printf("WiFi connected, getting IP address...\r\n");

    // 设置网络接口
    g_iface = netifapi_netif_find("wlan0");
    if (g_iface) {
        err_t ret;
        char* hostname = "hispark_env";
        ret = netifapi_set_hostname(g_iface, hostname, strlen(hostname));
        printf("netifapi_set_hostname: %d\r\n", ret);

        ret = netifapi_dhcp_start(g_iface);
        printf("netifapi_dhcp_start: %d\r\n", ret);

        osDelay(OS_SLEEP_1000MS); // 等待DHCP分配IP

        ret = netifapi_netif_common(g_iface, dhcp_clients_info_show, NULL);
        printf("netifapi_netif_common: %d\r\n", ret);
    }

    printf("WiFi connection setup completed!\r\n");
    return netId;
}

void DisconnectWithHotspot(int netId)
{
    printf("Disconnecting WiFi...\r\n");

    if (g_iface) {
        err_t ret = netifapi_dhcp_stop(g_iface);
        printf("netifapi_dhcp_stop: %d\r\n", ret);
    }

    WifiErrorCode errCode = Disconnect();
    printf("Disconnect: %d\r\n", errCode);

    errCode = UnRegisterWifiEvent(&g_defaultWifiEventListener);
    printf("UnRegisterWifiEvent: %d\r\n", errCode);

    RemoveDevice(netId);
    printf("RemoveDevice: %d\r\n", errCode);

    errCode = DisableWifi();
    printf("DisableWifi: %d\r\n", errCode);

    printf("WiFi disconnected!\r\n");
}

void WifiStaReadyWait(void)
{
    WifiDeviceConfig config = {0};
    
    // 配置WiFi参数
    if (strcpy_s(config.ssid, sizeof(config.ssid), CONFIG_AP_SSID) != 0) {
        printf("Failed to set SSID\r\n");
        return;
    }
    if (strcpy_s(config.preSharedKey, sizeof(config.preSharedKey), CONFIG_AP_PWD) != 0) {
        printf("Failed to set password\r\n");
        return;
    }
    config.securityType = WIFI_SEC_TYPE_PSK;

    printf("Connecting to WiFi: %s\r\n", CONFIG_AP_SSID);
    
    int netId = ConnectToHotspot(&config);
    if (netId < 0) {
        printf("Failed to connect to WiFi!\r\n");
        return;
    }

    // 等待获取IP地址
    ip4_addr_t ipAddr;
    ip4_addr_t ipAny;
    IP4_ADDR(&ipAny, 0, 0, 0, 0);
    IP4_ADDR(&ipAddr, 0, 0, 0, 0);

    int retry = 0;
    while (memcmp(&ipAddr, &ipAny, sizeof(ip4_addr_t)) == 0 && retry < 30) {
        IOT_LOG_DEBUG("Wait the DHCP READY");
        hi_sleep(OS_SLEEP_1000MS);
        if (g_iface) {
            netifapi_netif_get_addr(g_iface, &ipAddr, NULL, NULL);
        }
        retry++;
    }

    if (memcmp(&ipAddr, &ipAny, sizeof(ip4_addr_t)) == 0) {
        printf("Failed to get IP address!\r\n");
    } else {
        printf("WiFi connection ready! IP: %s\r\n", ip4addr_ntoa(&ipAddr));
        IOT_LOG_DEBUG("wifi sta dhcp done");
    }
} 