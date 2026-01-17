#include "wifi_connect.h"
#include <stdio.h>
#include <string.h>
#include "cmsis_os2.h"
#include "middleware/services/wifi/wifi_device.h"
#include "middleware/services/wifi/wifi_device_config.h"
#include "middleware/services/wifi/wifi_linked_info.h"
#include "errcode.h"

int wifi_connect(const char *ssid, const char *psk)
{
    errcode_t ret = wifi_init();
    if (ret != ERRCODE_SUCC) {
        printf("[WIFI] 初始化失败，错误码: %d\n", ret);
        return -1;
    }
    ret = wifi_sta_enable();
    if (ret != ERRCODE_SUCC) {
        printf("[WIFI] STA 启用失败，错误码: %d\n", ret);
        return -1;
    }
    wifi_sta_config_stru config;
    memset(&config, 0, sizeof(config));
    strncpy((char*)config.ssid, ssid, WIFI_MAX_SSID_LEN - 1);
    strncpy((char*)config.pre_shared_key, psk, WIFI_MAX_KEY_LEN - 1);
    config.security_type = WIFI_SEC_TYPE_WPA2PSK;
    config.ip_type = DHCP;
    ret = wifi_sta_connect(&config);
    if (ret != ERRCODE_SUCC) {
        printf("[WIFI] 连接失败，错误码: %d\n", ret);
        return -1;
    }
    printf("[WIFI] 连接请求已发送，SSID: %s\n", ssid);
    int timeout = 10;
    while (timeout > 0) {
        wifi_linked_info_stru wifi_info;
        ret = wifi_sta_get_ap_info(&wifi_info);
        if (ret == ERRCODE_SUCC && wifi_info.conn_state == WIFI_CONNECTED) {
            printf("[WIFI] 连接成功，SSID: %s\n", wifi_info.ssid);
            return 0;
        }
        osDelay(1000);
        timeout--;
    }
    printf("[WIFI] 连接超时\n");
    return -1;
} 