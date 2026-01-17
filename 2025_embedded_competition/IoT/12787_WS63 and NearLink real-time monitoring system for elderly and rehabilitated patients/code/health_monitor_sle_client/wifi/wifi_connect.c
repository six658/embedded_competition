

#include "lwip/netifapi.h"
#include "wifi_hotspot.h"
#include "wifi_hotspot_config.h"
#include "stdlib.h"
#include "uart.h"
#include "lwip/nettool/misc.h"
#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "wifi_connect.h"

#define WIFI_SCAN_AP_LIMIT 64
#define WIFI_CONN_STATUS_MAX_GET_TIMES 5 
#define DHCP_BOUND_STATUS_MAX_GET_TIMES 20 
#define WIFI_STA_IP_MAX_GET_TIMES 5 

static errcode_t example_get_match_network(const char *expected_ssid,
                                         const char *key,
                                         wifi_sta_config_stru *expected_bss)
{
    uint32_t num = WIFI_SCAN_AP_LIMIT;
    uint32_t bss_index = 0;

    uint32_t scan_len = sizeof(wifi_scan_info_stru) * WIFI_SCAN_AP_LIMIT;
    wifi_scan_info_stru *result = osal_kmalloc(scan_len, OSAL_GFP_ATOMIC);
    if (result == NULL) {
        return ERRCODE_MALLOC;
    }

    memset_s(result, scan_len, 0, scan_len);
    if (wifi_sta_get_scan_info(result, &num) != ERRCODE_SUCC) {
        osal_kfree(result);
        return ERRCODE_FAIL;
    }

    for (bss_index = 0; bss_index < num; bss_index++) {
        if (strlen(expected_ssid) == strlen(result[bss_index].ssid)) {
            if (memcmp(expected_ssid, result[bss_index].ssid, strlen(expected_ssid)) == 0) {
                break;
            }
        }
    }

    if (bss_index >= num) {
        osal_kfree(result);
        return ERRCODE_FAIL;
    }

    if (memcpy_s(expected_bss->ssid, WIFI_MAX_SSID_LEN, result[bss_index].ssid, WIFI_MAX_SSID_LEN) != EOK) {
        osal_kfree(result);
        return ERRCODE_MEMCPY;
    }
    if (memcpy_s(expected_bss->bssid, WIFI_MAC_LEN, result[bss_index].bssid, WIFI_MAC_LEN) != EOK) {
        osal_kfree(result);
        return ERRCODE_MEMCPY;
    }
    expected_bss->security_type = result[bss_index].security_type;
    if (memcpy_s(expected_bss->pre_shared_key, WIFI_MAX_KEY_LEN, key, strlen(key)) != EOK) {
        osal_kfree(result);
        return ERRCODE_MEMCPY;
    }
    expected_bss->ip_type = DHCP;
    osal_kfree(result);
    return ERRCODE_SUCC;
}

errcode_t wifi_connect(void)
{
    printf("\r\n");
    printf("====== WiFi连接函数被调用 ======\r\n");
    printf("\r\n");
    
    char ifname[WIFI_IFNAME_MAX_SIZE + 1] = "wlan0";
    wifi_sta_config_stru expected_bss = {0};
    const char expected_ssid[] = CONFIG_WIFI_SSID;
    const char key[] = CONFIG_WIFI_PWD;
    struct netif *netif_p = NULL;
    wifi_linked_info_stru wifi_status;
    uint8_t index = 0;

    PRINT("WiFi: 开始连接 '%s'\r\n", expected_ssid);
    printf("WiFi: 密码为 '%s'\r\n", key);

    
    printf("WiFi: 等待WiFi初始化...\r\n");
    while (wifi_is_wifi_inited() == 0) {
        (void)osDelay(10);
    }
    printf("WiFi: 初始化完成\r\n");

    
    printf("WiFi: 使能STA...\r\n");
    if (wifi_sta_enable() != ERRCODE_SUCC) {
        PRINT("WiFi: STA使能失败\r\n");
        return ERRCODE_FAIL;
    }
    printf("WiFi: STA使能成功\r\n");

    do {
        PRINT("WiFi: 开始扫描\r\n");
        (void)osDelay(100);
        
        
        printf("WiFi: 执行扫描...\r\n");
        if (wifi_sta_scan() != ERRCODE_SUCC) {
            PRINT("WiFi: 扫描失败，重试\r\n");
            continue;
        }
        printf("WiFi: 扫描命令执行成功\r\n");

        (void)osDelay(300);

        
        printf("WiFi: 搜索热点 '%s'...\r\n", expected_ssid);
        if (example_get_match_network(expected_ssid, key, &expected_bss) != ERRCODE_SUCC) {
            PRINT("WiFi: 未找到AP '%s'，重试\r\n", expected_ssid);
            continue;
        }

        PRINT("WiFi: 找到AP，开始连接\r\n");
        
        
        printf("WiFi: 发送连接命令...\r\n");
        if (wifi_sta_connect(&expected_bss) != ERRCODE_SUCC) {
            PRINT("WiFi: 连接命令失败，重试\r\n");
            continue;
        }
        printf("WiFi: 连接命令发送成功\r\n");

        
        printf("WiFi: 等待连接结果...\r\n");
        for (index = 0; index < WIFI_CONN_STATUS_MAX_GET_TIMES; index++) {
            (void)osDelay(50);
            memset_s(&wifi_status, sizeof(wifi_linked_info_stru), 0, sizeof(wifi_linked_info_stru));
            if (wifi_sta_get_ap_info(&wifi_status) != ERRCODE_SUCC) {
                printf("WiFi: 获取连接信息失败，继续等待...\r\n");
                continue;
            }
            if (wifi_status.conn_state == WIFI_CONNECTED) {
                printf("WiFi: 连接状态已确认\r\n");
                break;
            }
            printf("WiFi: 等待连接... %d/%d\r\n", index+1, WIFI_CONN_STATUS_MAX_GET_TIMES);
        }
        
        if (wifi_status.conn_state == WIFI_CONNECTED) {
            PRINT("WiFi: 连接成功\r\n");
            break; 
        } else {
            PRINT("WiFi: 连接超时，重试\r\n");
        }
    } while (1);

    
    netif_p = netifapi_netif_find(ifname);
    if (netif_p == NULL) {
        PRINT("WiFi: 网络接口查找失败\r\n");
        return ERRCODE_FAIL;
    }

    PRINT("WiFi: 启动DHCP\r\n");
    if (netifapi_dhcp_start(netif_p) != ERR_OK) {
        PRINT("WiFi: DHCP启动失败\r\n");
        return ERRCODE_FAIL;
    }

    for (uint8_t i = 0; i < DHCP_BOUND_STATUS_MAX_GET_TIMES; i++) {
        (void)osDelay(50);
        if (netifapi_dhcp_is_bound(netif_p) == ERR_OK) {
            PRINT("WiFi: DHCP绑定成功\r\n");
            break;
        }
    }

    for (uint8_t i = 0; i < WIFI_STA_IP_MAX_GET_TIMES; i++) {
        osDelay(1);
        if (netif_p->ip_addr.u_addr.ip4.addr != 0) {
            PRINT("WiFi: IP地址 %u.%u.%u.%u\r\n", 
                  (netif_p->ip_addr.u_addr.ip4.addr & 0x000000ff),
                  (netif_p->ip_addr.u_addr.ip4.addr & 0x0000ff00) >> 8,
                  (netif_p->ip_addr.u_addr.ip4.addr & 0x00ff0000) >> 16,
                  (netif_p->ip_addr.u_addr.ip4.addr & 0xff000000) >> 24);

            
            PRINT("WiFi: 连接完成\r\n");
            return ERRCODE_SUCC;
        }
    }
    
    PRINT("WiFi: 获取IP失败\r\n");
    return ERRCODE_FAIL;
}


bool wifi_is_connected(void)
{
    char ifname[WIFI_IFNAME_MAX_SIZE + 1] = "wlan0";
    struct netif *netif_p = NULL;
    
    
    netif_p = netifapi_netif_find(ifname);
    if (netif_p == NULL) {
        return false;
    }
    
    
    if (netif_p->ip_addr.u_addr.ip4.addr != 0) {
        return true;
    }
    
    return false;
} 