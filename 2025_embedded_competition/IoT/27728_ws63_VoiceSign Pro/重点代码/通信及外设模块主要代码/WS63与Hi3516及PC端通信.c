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
#include "hi_uart.h"  // 包含UART驱动头文件

#define WIFI_TASK_STACK_SIZE 0x2000
#define WIFI_SCAN_AP_LIMIT 64
#define WIFI_CONN_STATUS_MAX_GET_TIMES 5
#define DHCP_BOUND_STATUS_MAX_GET_TIMES 20
#define WIFI_STA_IP_MAX_GET_TIMES 5

#define CONFIG_WIFI_SSID "a"
#define CONFIG_WIFI_PWD "qwertyuiop"
#define CONFIG_SERVER_IP "192.168.3.253"
#define CONFIG_SERVER_PORT 6789

// SLE通信配置
#define SLE_UART_PORT HI_UART_IDX_0  // 使用UART0进行SLE通信
#define SLE_UART_BAUDRATE 115200
#define SLE_UART_DATA_BIT HI_UART_DATA_BIT_8
#define SLE_UART_STOP_BIT HI_UART_STOP_BIT_1
#define SLE_UART_PARITY HI_UART_PARITY_NONE

// 图片传输相关定义
#define MAX_PACKET_SIZE 1400
#define IMAGE_HEADER_MAGIC 0xABCD1234
#define IMAGE_FRAGMENT_SIZE 1400
#define ACK_TIMEOUT_MS 2000
#define MAX_RETRY_COUNT 3
#define MAX_IMAGE_SIZE (300 * 1024)  // 最大300KB图片

// SLE通信协议定义
#define SLE_START_MARKER 0xA5
#define SLE_END_MARKER 0x5A
#define SLE_HEADER_SIZE 8
#define SLE_MAX_PAYLOAD_SIZE 1024

typedef struct {
    uint32_t magic;
    uint32_t total_size;
    uint32_t fragment_count;
} ImageHeader;

typedef struct {
    uint32_t fragment_index;
    uint32_t fragment_size;
    uint8_t data[IMAGE_FRAGMENT_SIZE];
} ImageFragment;

// SLE数据包结构
typedef struct {
    uint8_t start_marker;
    uint8_t packet_type;
    uint16_t payload_size;
    uint16_t sequence;
    uint8_t reserved;
    uint8_t end_marker;
    uint8_t payload[SLE_MAX_PAYLOAD_SIZE];
} __attribute__((packed)) SLEPacket;

static char g_client_ip[16] = {0}; // 存储客户端IP地址
static uint8_t *g_image_buffer = NULL; // 存储接收到的图片数据
static uint32_t g_image_size = 0; // 存储图片大小
static hi_uart_handle g_uart_handle = NULL; // UART句柄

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

// 初始化SLE UART通信
static int init_sle_uart(void)
{
    hi_uart_attribute uart_attr = {
        .baud_rate = SLE_UART_BAUDRATE,
        .data_bits = SLE_UART_DATA_BIT,
        .stop_bits = SLE_UART_STOP_BIT,
        .parity = SLE_UART_PARITY,
        .fifo_en = HI_TRUE
    };

    if (hi_uart_init(SLE_UART_PORT, &uart_attr, &g_uart_handle) != HI_ERR_SUCCESS) {
        printf("SLE UART init failed!\r\n");
        return -1;
    }
    
    printf("SLE UART init success!\r\n");
    return 0;
}

// 从Hi3516接收图片数据
static int receive_image_from_hi3516(void)
{
    SLEPacket packet;
    uint32_t total_received = 0;
    uint16_t expected_sequence = 0;
    uint32_t image_size = 0;
    int ret;
    
    // 等待起始包（包含图片大小）
    while (1) {
        ret = hi_uart_read(g_uart_handle, &packet, sizeof(SLEPacket), 5000); // 5秒超时
        if (ret <= 0) {
            printf("Timeout waiting for image start packet\r\n");
            return -1;
        }
        
        // 验证起始和结束标记
        if (packet.start_marker != SLE_START_MARKER || packet.end_marker != SLE_END_MARKER) {
            printf("Invalid packet markers: %02X %02X\r\n", packet.start_marker, packet.end_marker);
            continue;
        }
        
        // 检查包类型 (0x01 = 图片信息包)
        if (packet.packet_type == 0x01) {
            // 解析图片大小
            if (packet.payload_size == 4) {
                memcpy(&image_size, packet.payload, 4);
                printf("Receiving image size: %u bytes\r\n", image_size);
                
                // 分配图片缓冲区
                if (g_image_buffer != NULL) {
                    osal_kfree(g_image_buffer);
                }
                g_image_buffer = osal_kmalloc(image_size, OSAL_GFP_KERNEL);
                if (g_image_buffer == NULL) {
                    printf("Failed to allocate %u bytes for image\r\n", image_size);
                    return -1;
                }
                g_image_size = image_size;
                break;
            }
        }
    }
    
    // 接收图片数据包
    while (total_received < image_size) {
        ret = hi_uart_read(g_uart_handle, &packet, sizeof(SLEPacket), 5000); // 5秒超时
        if (ret <= 0) {
            printf("Timeout waiting for image data packet\r\n");
            return -1;
        }
        
        // 验证起始和结束标记
        if (packet.start_marker != SLE_START_MARKER || packet.end_marker != SLE_END_MARKER) {
            printf("Invalid packet markers: %02X %02X\r\n", packet.start_marker, packet.end_marker);
            continue;
        }
        
        // 检查包类型 (0x02 = 图片数据包)
        if (packet.packet_type != 0x02) {
            printf("Unexpected packet type: %02X\r\n", packet.packet_type);
            continue;
        }
        
        // 检查序列号
        if (packet.sequence != expected_sequence) {
            printf("Sequence mismatch: expected %u, got %u\r\n", expected_sequence, packet.sequence);
            continue;
        }
        
        // 复制数据到图片缓冲区
        uint32_t copy_size = (total_received + packet.payload_size > image_size) ? 
                             (image_size - total_received) : packet.payload_size;
        
        memcpy(g_image_buffer + total_received, packet.payload, copy_size);
        total_received += copy_size;
        expected_sequence++;
        
        printf("Received %u/%u bytes (%.1f%%)\r\n", 
               total_received, image_size, (float)total_received/image_size*100);
    }
    
    printf("Image received successfully: %u bytes\r\n", total_received);
    return 0;
}

// 发送图片到服务器
static int send_image_to_server(int sock_fd, const struct sockaddr_in *server_addr)
{
    if (g_image_buffer == NULL || g_image_size == 0) {
        printf("No image to send!\r\n");
        return -1;
    }
    
    int ret;
    int retry_count;
    int fragment_count = (g_image_size + IMAGE_FRAGMENT_SIZE - 1) / IMAGE_FRAGMENT_SIZE;
    socklen_t addr_len = sizeof(struct sockaddr_in);
    
    // 发送图片头信息
    ImageHeader header = {
        .magic = IMAGE_HEADER_MAGIC,
        .total_size = g_image_size,
        .fragment_count = fragment_count
    };
    
    printf("Sending image header: size=%u, fragments=%u\n", g_image_size, fragment_count);
    ret = sendto(sock_fd, &header, sizeof(header), 0, 
                (struct sockaddr *)server_addr, addr_len);
    if (ret < 0) {
        printf("Failed to send image header: %d\n", errno);
        return -1;
    }
    
    // 等待ACK
    char ack_buf[4];
    struct timeval timeout = {.tv_sec = ACK_TIMEOUT_MS / 1000, 
                             .tv_usec = (ACK_TIMEOUT_MS % 1000) * 1000};
    setsockopt(sock_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    
    ret = recvfrom(sock_fd, ack_buf, sizeof(ack_buf), 0, NULL, NULL);
    if (ret != 4 || memcmp(ack_buf, "ACK", 4) != 0) {
        printf("Header ACK timeout or invalid\n");
        return -1;
    }
    
    // 发送图片分片
    for (uint32_t i = 0; i < fragment_count; i++) {
        uint32_t offset = i * IMAGE_FRAGMENT_SIZE;
        uint32_t fragment_size = (i == fragment_count - 1) ? 
                                (g_image_size - offset) : IMAGE_FRAGMENT_SIZE;
        
        ImageFragment fragment = {
            .fragment_index = i,
            .fragment_size = fragment_size
        };
        memcpy(fragment.data, g_image_buffer + offset, fragment_size);
        
        retry_count = 0;
        while (retry_count < MAX_RETRY_COUNT) {
            printf("Sending fragment %u/%u (size=%u)\n", i+1, fragment_count, fragment_size);
            ret = sendto(sock_fd, &fragment, sizeof(ImageFragment) - 
                  (IMAGE_FRAGMENT_SIZE - fragment_size), 0,
                  (struct sockaddr *)server_addr, addr_len);
                  
            if (ret < 0) {
                printf("Failed to send fragment %u: %d\n", i, errno);
                retry_count++;
                osDelay(100);
                continue;
            }
            
            // 等待ACK
            ret = recvfrom(sock_fd, ack_buf, sizeof(ack_buf), 0, NULL, NULL);
            if (ret == 4 && memcmp(ack_buf, "ACK", 4) == 0) {
                printf("Fragment %u ACK received\n", i);
                break;
            } else if (retry_count < MAX_RETRY_COUNT - 1) {
                printf("Fragment %u ACK timeout, retrying...\n", i);
                retry_count++;
                osDelay(100);
            } else {
                printf("Fragment %u failed after %d retries\n", i, MAX_RETRY_COUNT);
                return -1;
            }
        }
    }
    
    return 0;
}

// 接收服务器返回的文本
static int receive_text_from_server(int sock_fd, char *buffer, int buf_size)
{
    struct timeval timeout = {.tv_sec = 5, .tv_usec = 0};
    setsockopt(sock_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    
    int ret = recvfrom(sock_fd, buffer, buf_size - 1, 0, NULL, NULL);
    if (ret > 0) {
        buffer[ret] = '\0'; // 确保字符串结束
        return ret;
    }
    
    return -1;
}

int sta_sample_init(const char *argument)
{
    argument = argument;
    int sock_fd;
    struct sockaddr_in server_addr;
    char recv_buf[256];
    char send_buf[128];
    int ret;

    wifi_event_stru wifi_event_cb = {0};

    wifi_event_cb.wifi_event_scan_state_changed = wifi_scan_state_changed;
    wifi_event_cb.wifi_event_connection_changed = wifi_connection_changed;
    
    if (wifi_register_event_cb(&wifi_event_cb) != 0) {
        printf("wifi_event_cb register fail.\r\n");
        return -1;
    }
    printf("wifi_event_cb register succ.\r\n");

    // 初始化SLE UART通信
    if (init_sle_uart() != 0) {
        return -1;
    }

    while (wifi_is_wifi_inited() == 0) {
        (void)osDelay(10);
    }
    wifi_connect();

    printf("create socket start! \r\n");
    if ((sock_fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        printf("create socket failed! %d\n", errno);
        return -1;
    }
    printf("create socket succ!\r\n");

    // 配置服务器地址
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(CONFIG_SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(CONFIG_SERVER_IP);

    // 发送连接消息
    snprintf(send_buf, sizeof(send_buf), "CONNECTED:%s", g_client_ip);
    sendto(sock_fd, send_buf, strlen(send_buf), 0, 
          (struct sockaddr *)&server_addr, sizeof(server_addr));
    printf("Sent connection message: %s\n", send_buf);

    // 主循环：接收图片、发送图片、接收文本
    while (1) {
        // 1. 从Hi3516接收图片
        printf("\n=== Receiving image from Hi3516 via SLE ===\n");
        if (receive_image_from_hi3516() == 0) {
            printf("Image received from Hi3516: %u bytes\n", g_image_size);
            
            // 2. 发送图片到服务器
            printf("\n=== Sending image to server ===\n");
            if (send_image_to_server(sock_fd, &server_addr) == 0) {
                printf("Image sent to server successfully\n");
                
                // 3. 接收服务器返回的文本
                if (receive_text_from_server(sock_fd, recv_buf, sizeof(recv_buf)) > 0) {
                    printf("Received from server: %s\n", recv_buf);
                    
                    // 4. 将服务器响应转发给Hi3516（可选）
                    // 这里可以根据需要将响应通过SLE发送回Hi3516
                } else {
                    printf("No text response from server\n");
                }
            } else {
                printf("Failed to send image to server\n");
            }
            
            // 释放图片缓冲区
            if (g_image_buffer != NULL) {
                osal_kfree(g_image_buffer);
                g_image_buffer = NULL;
                g_image_size = 0;
            }
        } else {
            printf("Failed to receive image from Hi3516\n");
        }
        
        // 等待5秒后再次尝试
        osDelay(5000);
    }
    
    lwip_close(sock_fd);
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
        printf("Create sta_sample_task fail.\r\n");
    }
    printf("Create sta_sample_task succ.\r\n");
}

app_run(sta_sample);