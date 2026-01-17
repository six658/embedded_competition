/*
 * Copyright (c) 2024 HiSilicon Technologies CO., Ltd.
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

#include "lwip/netifapi.h"
#include "wifi_hotspot.h"
#include "wifi_hotspot_config.h"
#include "stdlib.h"
#include "uart.h"
#include "lwip/nettool/misc.h"
#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "wifi_device.h"
#include "wifi_event.h"
#include "lwip/sockets.h"
#include "lwip/ip4_addr.h"

#define WIFI_TASK_STACK_SIZE 0x2000
#define WIFI_SCAN_AP_LIMIT 64
#define WIFI_CONN_STATUS_MAX_GET_TIMES 5
#define DHCP_BOUND_STATUS_MAX_GET_TIMES 20
#define WIFI_STA_IP_MAX_GET_TIMES 5

#define CONFIG_WIFI_SSID "a"
#define CONFIG_WIFI_PWD "qwertyuiop"
#define CONFIG_SERVER_IP "192.168.3.253"
#define CONFIG_SERVER_PORT 6789
#define PC_RECV_PORT 6788  // 用于接收PC端消息的端口

static char g_client_ip[16] = {0}; // 存储客户端IP地址
static int g_sock_fd = -1;         // 用于发送消息的socket
static int g_recv_sock = -1;       // 用于接收PC消息的socket
static struct sockaddr_in g_server_addr; // 服务器地址

static void wifi_scan_state_changed(td_s32 state, td_s32 size)
{
    UNUSED(state);
    UNUSED(size);
    printf("Scan done!\r\n");
    return;
}

static void wifi_connection_changed(td_s32 state, const wifi_linked_info_stru *info, td_s32 reason_code)
{
    UNUSED(reason_code);

    if (state == WIFI_STATE_AVALIABLE)
        printf("[WiFi]:%s, [RSSI]:%d\r\n", info->ssid, info->rssi);
}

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

static errcode_t wifi_connect(void)
{
    char ifname[WIFI_IFNAME_MAX_SIZE + 1] = "wlan0";
    wifi_sta_config_stru expected_bss = {0};
    const char expected_ssid[] = CONFIG_WIFI_SSID;
    const char key[] = CONFIG_WIFI_PWD;
    struct netif *netif_p = NULL;
    wifi_linked_info_stru wifi_status;
    uint8_t index = 0;

    if (wifi_sta_enable() != ERRCODE_SUCC) {
        printf("STA enbale fail !\r\n");
        return ERRCODE_FAIL;
    }
    
    do {
        printf("Start Scan !\r\n");
        (void)osDelay(100);
        if (wifi_sta_scan() != ERRCODE_SUCC) {
            printf("STA scan fail, try again !\r\n");
            continue;
        }

        (void)osDelay(300);

        if (example_get_match_network(expected_ssid, key, &expected_bss) != ERRCODE_SUCC) {
            printf("Can not find AP, try again !\r\n");
            continue;
        }

        printf("STA start connect.\r\n");
        if (wifi_sta_connect(&expected_bss) != ERRCODE_SUCC) {
            continue;
        }

        for (index = 0; index < WIFI_CONN_STATUS_MAX_GET_TIMES; index++) {
            (void)osDelay(50);
            memset_s(&wifi_status, sizeof(wifi_linked_info_stru), 0, sizeof(wifi_linked_info_stru));
            if (wifi_sta_get_ap_info(&wifi_status) != ERRCODE_SUCC) {
                continue;
            }
            if (wifi_status.conn_state == WIFI_CONNECTED) {
                break;
            }
        }
        if (wifi_status.conn_state == WIFI_CONNECTED) {
            break;
        }
    } while (1);

    netif_p = netifapi_netif_find(ifname);
    if (netif_p == NULL) {
        return ERRCODE_FAIL;
    }

    if (netifapi_dhcp_start(netif_p) != ERR_OK) {
        printf("STA DHCP Fail.\r\n");
        return ERRCODE_FAIL;
    }

    for (uint8_t i = 0; i < DHCP_BOUND_STATUS_MAX_GET_TIMES; i++) {
        (void)osDelay(50);
        if (netifapi_dhcp_is_bound(netif_p) == ERR_OK) {
            printf("STA DHCP bound success.\r\n");
            break;
        }
    }

    for (uint8_t i = 0; i < WIFI_STA_IP_MAX_GET_TIMES; i++) {
        osDelay(1);
        if (netif_p->ip_addr.u_addr.ip4.addr != 0) {
            // 保存IP地址到全局变量
            snprintf(g_client_ip, sizeof(g_client_ip), "%u.%u.%u.%u",
                    (netif_p->ip_addr.u_addr.ip4.addr & 0x000000ff),
                    (netif_p->ip_addr.u_addr.ip4.addr & 0x0000ff00) >> 8,
                    (netif_p->ip_addr.u_addr.ip4.addr & 0x00ff0000) >> 16,
                    (netif_p->ip_addr.u_addr.ip4.addr & 0xff000000) >> 24);

            printf("STA IP %s\r\n", g_client_ip);
            printf("STA connect success.\r\n");
            return ERRCODE_SUCC;
        }
    }
    printf("STA connect fail.\r\n");
    return ERRCODE_FAIL;
}

// 接收PC消息并处理的函数
static void process_pc_message(const char *message)
{
    // 1. 通过语音模块播报
    voice_play(message);
    
    // 2. 转发给服务器
    if (g_sock_fd >= 0) {
        char send_buf[300];
        snprintf(send_buf, sizeof(send_buf), "[PC消息]: %s [IP:%s]", message, g_client_ip);
        sendto(g_sock_fd, send_buf, strlen(send_buf), 0, 
              (struct sockaddr *)&g_server_addr, sizeof(g_server_addr));
        printf("转发消息到服务器: %s\n", send_buf);
    }
}

// 接收PC消息的线程函数
static void pc_message_receiver(void *argument)
{
    struct sockaddr_in recv_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    char recv_buf[256];
    int recv_len;
    
    // 创建接收PC消息的socket
    if ((g_recv_sock = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        printf("创建接收socket失败!\r\n");
        return;
    }
    
    // 设置接收超时（100ms）
    struct timeval timeout;
    timeout.tv_sec = 0;
    timeout.tv_usec = 100000;
    setsockopt(g_recv_sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    
    // 绑定本地端口
    recv_addr.sin_family = AF_INET;
    recv_addr.sin_port = htons(PC_RECV_PORT);
    recv_addr.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(g_recv_sock, (struct sockaddr *)&recv_addr, sizeof(recv_addr)) < 0) {
        printf("绑定接收端口失败!\r\n");
        lwip_close(g_recv_sock);
        g_recv_sock = -1;
        return;
    }
    
    printf("PC消息接收器已就绪，端口 %d\n", PC_RECV_PORT);
    
    while (1) {
        // 接收PC端发送的消息
        recv_len = recvfrom(g_recv_sock, recv_buf, sizeof(recv_buf) - 1, 0, 
                           (struct sockaddr *)&client_addr, &addr_len);
        
        if (recv_len > 0) {
            recv_buf[recv_len] = '\0'; // 确保字符串结束
            
            printf("收到PC消息: %s\n", recv_buf);
            
            // 处理PC消息（播报并转发）
            process_pc_message(recv_buf);
        } else if (recv_len == 0) {
            // 空数据包，忽略
        } else {
            // 超时或其他错误，继续等待
        }
        
        osDelay(10);
    }
}

int sta_sample_init(const char *argument)
{
    argument = argument;
    char send_buf[256];
    
    wifi_event_stru wifi_event_cb = {0};

    wifi_event_cb.wifi_event_scan_state_changed = wifi_scan_state_changed;
    wifi_event_cb.wifi_event_connection_changed = wifi_connection_changed;
    
    if (wifi_register_event_cb(&wifi_event_cb) != 0) {
        printf("注册WiFi事件回调失败.\r\n");
        return -1;
    }
    printf("注册WiFi事件回调成功.\r\n");

    while (wifi_is_wifi_inited() == 0) {
        (void)osDelay(10);
    }
    wifi_connect();

    printf("创建socket... \r\n");
    if ((g_sock_fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        printf("创建socket失败!\r\n");
        return 0;
    }
    printf("创建socket成功!\r\n");

    // 设置服务器地址
    memset(&g_server_addr, 0, sizeof(g_server_addr));
    g_server_addr.sin_family = AF_INET;
    g_server_addr.sin_port = htons(CONFIG_SERVER_PORT);
    g_server_addr.sin_addr.s_addr = inet_addr(CONFIG_SERVER_IP);

    // 连接后发送初始化消息
    snprintf(send_buf, sizeof(send_buf), "设备已连接! [IP:%s]\r\n", g_client_ip);
    sendto(g_sock_fd, send_buf, strlen(send_buf), 0, 
          (struct sockaddr *)&g_server_addr, sizeof(g_server_addr));
    printf("发送初始化消息: %s\n", send_buf);

    // 创建接收PC消息的线程
    osThreadAttr_t recv_attr = {
        .name = "pc_recv_task",
        .stack_size = 2048,
        .priority = osPriorityNormal,
    };
    if (osThreadNew(pc_message_receiver, NULL, &recv_attr) == NULL) {
        printf("创建PC接收线程失败!\r\n");
    } else {
        printf("创建PC接收线程成功!\r\n");
    }

    // 主线程进入空闲状态，所有工作由接收线程处理
    while (1) {
        osDelay(1000); // 空闲等待
    }
    
    // 清理资源（通常不会执行到这里）
    lwip_close(g_sock_fd);
    if (g_recv_sock >= 0) lwip_close(g_recv_sock);
    return 0;
}

static void sta_sample(void)
{
    osThreadAttr_t attr;
    attr.name = "sta_sample_task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = WIFI_TASK_STACK_SIZE;
    attr.priority = osPriorityNormal;
    if (osThreadNew((osThreadFunc_t)sta_sample_init, NULL, &attr) == NULL) {
        printf("创建sta_sample_task失败.\r\n");
    }
    printf("创建sta_sample_task成功.\r\n");
}

app_run(sta_sample);