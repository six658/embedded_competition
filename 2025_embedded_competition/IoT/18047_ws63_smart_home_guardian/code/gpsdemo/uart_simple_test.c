/*
 * 简单串口测试程序
 * 用于诊断串口配置问题
 */

#include "pinctrl.h"
#include "uart.h"
#include "soc_osal.h"
#include "app_init.h"
#include <string.h>
#include <stdio.h>

// 串口配置
#define UART_BAUDRATE 9600
#define UART_BUFFER_SIZE 256
#define UART_TXD_PIN 15
#define UART_RXD_PIN 16
#define UART_BUS_ID 1

static uint8_t g_uart_rx_buff[UART_BUFFER_SIZE] = {0};

// 简单的串口初始化
static void simple_uart_init(void)
{
    printf("=== 简单串口测试 ===\r\n");
    
    // 初始化引脚
    printf("初始化引脚...\r\n");
    uapi_pin_set_mode(UART_TXD_PIN, 1);
    uapi_pin_set_mode(UART_RXD_PIN, 1);
    
    // 反初始化串口
    uapi_uart_deinit(UART_BUS_ID);
    
    // 配置串口参数
    uart_attr_t attr = {
        .baud_rate = UART_BAUDRATE,
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity = UART_PARITY_NONE,
        .flow_ctrl = UART_FLOW_CTRL_SOFT
    };
    
    uart_pin_config_t pin_config = {
        .tx_pin = UART_TXD_PIN,
        .rx_pin = UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    
    uart_buffer_config_t buffer_config = {
        .rx_buffer = g_uart_rx_buff,
        .rx_buffer_size = UART_BUFFER_SIZE
    };
    
    printf("串口配置: 波特率=%d, 数据位=8, 停止位=1, 校验位=无\r\n", UART_BAUDRATE);
    printf("引脚配置: TX=%d, RX=%d\r\n", UART_TXD_PIN, UART_RXD_PIN);
    
    // 初始化串口
    int result = uapi_uart_init(UART_BUS_ID, &pin_config, &attr, NULL, &buffer_config);
    if (result != 0) {
        printf("串口初始化失败: %d\r\n", result);
        return;
    }
    
    printf("串口初始化成功!\r\n");
}

// 发送测试数据
static void send_test_data(void)
{
    const char* test_strings[] = {
        "Hello GPS!\r\n",
        "Test 123\r\n",
        "GPS Module Test\r\n"
    };
    
    printf("发送测试数据...\r\n");
    
    for (int i = 0; i < 3; i++) {
        printf("发送: %s", test_strings[i]);
        uapi_uart_write(UART_BUS_ID, (uint8_t*)test_strings[i], strlen(test_strings[i]), 1000);
        osal_mdelay(100);
    }
}

// 接收数据测试
static void receive_test_data(void)
{
    printf("开始接收数据测试...\r\n");
    
    for (int i = 0; i < 20; i++) {
        memset(g_uart_rx_buff, 0, UART_BUFFER_SIZE);
        int received = uapi_uart_read(UART_BUS_ID, g_uart_rx_buff, UART_BUFFER_SIZE, 100);
        
        if (received > 0) {
            printf("接收 %d 字节: ", received);
            
            // 显示接收到的数据
            for (int j = 0; j < received; j++) {
                if (g_uart_rx_buff[j] >= 32 && g_uart_rx_buff[j] <= 126) {
                    printf("%c", g_uart_rx_buff[j]);
                } else {
                    printf("\\x%02X", g_uart_rx_buff[j]);
                }
            }
            printf("\r\n");
        } else {
            printf("未接收到数据\r\n");
        }
        
        osal_mdelay(50);
    }
}

// 主测试函数
static void uart_simple_test(void)
{
    printf("=== 串口简单测试开始 ===\r\n");
    
    // 初始化串口
    simple_uart_init();
    
    // 发送测试数据
    send_test_data();
    
    // 接收数据测试
    receive_test_data();
    
    printf("=== 串口简单测试完成 ===\r\n");
}

// 应用入口
static void uart_test_entry(void)
{
    uart_simple_test();
}

// 注册应用
app_run(uart_test_entry); 