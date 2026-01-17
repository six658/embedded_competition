

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#include "cmsis_os2.h"
#include "pinctrl.h"
#include "uart.h"
#include "app_init.h"
#include "soc_osal.h"

#include "su03t_uart.h"


#define UART_TASK_STACK_SIZE 0x1000
#define UART_TASK_PRIORITY   25
#define UART_BUF_SIZE        32


const uint8_t UART_MSG_HEAD[2] = {0xAA, 0x55};
const uint8_t UART_MSG_FOOT[2] = {0x55, 0xAA};


const uint8_t HEALTH_DATA_REQUEST[6] = {0xAA, 0x55, 0x0A, 0x00 ,0x55, 0xAA};


#define SU03T_UART_BUS      UART_BUS_1
#define SU03T_BAUD_RATE     115200
#define SU03T_DATA_BITS     UART_DATA_BIT_8
#define SU03T_STOP_BITS     UART_STOP_BIT_1
#define SU03T_PARITY        UART_PARITY_NONE
#define SU03T_TX_PIN        GPIO_15
#define SU03T_RX_PIN        GPIO_16

static osThreadId_t g_su03t_uart_task_id = NULL;


static uint8_t uart_rx_buf[UART_BUF_SIZE];
static volatile int uart_rx_len = 0;


static health_data_t g_health_data = {0};

static uart_buffer_config_t uart_buffer_config = {
    .rx_buffer = uart_rx_buf,
    .rx_buffer_size = UART_BUF_SIZE
};


static bool is_health_data_request(const uint8_t *data, int length)
{
    if (data == NULL || length != 6) {
        return false;
    }
    
    return (memcmp(data, HEALTH_DATA_REQUEST, 6) == 0);
}


static void process_received_command(const uint8_t *data, int length)
{
    if (data == NULL || length <= 0) {
        printf("[SU03T] 处理指令失败: data=%p, length=%d\n", data, length);
        return;
    }
    
    printf("[SU03T] 接收到指令: ");
    for (int i = 0; i < length; i++) {
        printf("%02X ", data[i]);
    }
    printf("\n");
    
    
    printf("[SU03T] 检查是否为健康数据请求指令...\n");
    if (is_health_data_request(data, length)) {
        printf("[SU03T] 检测到健康数据请求指令\n");
        
        printf("[SU03T] 健康数据状态: data_available=%s, HR=%d, SYS=%d, DIA=%d, SpO2=%d\n",
               g_health_data.data_available ? "true" : "false",
               g_health_data.heart_rate,
               g_health_data.systolic,
               g_health_data.diastolic,
               g_health_data.spo2);
        
        if (g_health_data.data_available) {
            
            printf("[SU03T] 准备发送健康数据响应...\n");
            su03t_send_health_data_response(
                g_health_data.heart_rate,
                g_health_data.systolic,
                g_health_data.diastolic,
                g_health_data.spo2
            );
            printf("[SU03T] 健康数据响应已发送\n");
        } else {
            printf("[SU03T] 警告: 健康数据不可用\n");
        }
    } else {
        printf("[SU03T] 不是健康数据请求指令\n");
        printf("[SU03T] 期望指令: ");
        for (int i = 0; i < 6; i++) {
            printf("%02X ", HEALTH_DATA_REQUEST[i]);
        }
        printf("\n");
    }
}


static void uart_rx_callback(const void *buffer, uint16_t length, bool error)
{
    printf("[SU03T] UART RX Callback: buffer=%p, length=%d, error=%d\n", buffer, length, error);
    
    if (error || buffer == NULL || length == 0) {
        printf("[SU03T] UART RX Error: error=%d, buffer=%p, length=%d\n", error, buffer, length);
        return;
    }

    printf("[SU03T] 接收到原始数据: ");
    for (int i = 0; i < length && i < 10; i++) {
        printf("%02X ", ((uint8_t*)buffer)[i]);
    }
    printf("\n");

    if (length <= UART_BUF_SIZE) {
        if (memcpy_s(uart_rx_buf, UART_BUF_SIZE, buffer, length) == EOK) {
            uart_rx_len = length;
            printf("[SU03T] 数据已复制到缓冲区，长度=%d\n", uart_rx_len);
        } else {
            printf("[SU03T] 数据复制失败\n");
        }
    } else {
        printf("[SU03T] UART RX data too long: %d > %d\n", length, UART_BUF_SIZE);
    }
}


static int su03t_uart_init(void)
{
    if (uapi_pin_set_mode(SU03T_TX_PIN, PIN_MODE_1) != 0 ||
        uapi_pin_set_mode(SU03T_RX_PIN, PIN_MODE_1) != 0) {
        printf("SU03T: GPIO mux failed\n");
        return -1;
    }

    uart_attr_t attr = {
        .baud_rate = SU03T_BAUD_RATE,
        .data_bits = SU03T_DATA_BITS,
        .stop_bits = SU03T_STOP_BITS,
        .parity    = SU03T_PARITY
    };
    uart_pin_config_t pin_cfg = {
        .tx_pin = SU03T_TX_PIN,
        .rx_pin = SU03T_RX_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };

    uapi_uart_deinit(SU03T_UART_BUS);
    int ret = uapi_uart_init(SU03T_UART_BUS, &pin_cfg, &attr, NULL, &uart_buffer_config);
    if (ret != 0) {
        printf("SU03T: UART init failed, ret=%d\n", ret);
        return -1;
    }

    ret = uapi_uart_register_rx_callback(SU03T_UART_BUS, UART_RX_CONDITION_MASK_IDLE, 1, uart_rx_callback);
    if (ret != 0) {
        printf("SU03T: UART RX callback register failed, ret=%d\n", ret);
        return -1;
    }

    printf("SU03T: UART init success - Bus: %d, Baud: %d\n", SU03T_UART_BUS, SU03T_BAUD_RATE);
    return 0;
}


static void su03t_uart_task(void *argument)
{
    (void)argument;

    if (su03t_uart_init() != 0) {
        printf("SU03T UART initialization failed. Task will exit.\n");
        return;
    }

    printf("SU03T UART task started successfully\n");

    while (1) {
        
        if (uart_rx_len > 0) {
            printf("[SU03T] 任务循环: 检测到数据，长度=%d\n", uart_rx_len);
            process_received_command(uart_rx_buf, uart_rx_len);
            uart_rx_len = 0; 
        }
        osDelay(20); 
    }
}


errcode_t su03t_uart_task_init(void)
{
    const osThreadAttr_t attr = {
        .stack_size = UART_TASK_STACK_SIZE,
        .priority = osPriorityNormal,
        .name = "SU03T_UART_Task"
    };

    g_su03t_uart_task_id = osThreadNew((osThreadFunc_t)su03t_uart_task, NULL, &attr);
    if (g_su03t_uart_task_id == NULL) {
        printf("SU03T UART task creation failed!\n");
        return ERRCODE_FAIL;
    }

    printf("SU03T UART task created successfully\n");
    return ERRCODE_SUCC;
}


void su03t_send_fall_alert(void)
{
    uint8_t alert_cmd[6] = {0xAA, 0x55, 0x10, 0x01, 0x55, 0xAA};
    uapi_uart_write(SU03T_UART_BUS, alert_cmd, 6, 0);
    printf("[VEST SU03T] 已发送跌倒报警指令到su-03t\r\n");
}


void su03t_send_fall_alert_with_data(uint8_t heart_rate, uint8_t systolic, uint8_t diastolic, uint8_t spo2)
{
    uint8_t alert_cmd[9] = {0xAA, 0x55, 0x05, heart_rate, systolic, diastolic, spo2, 0x55, 0xAA};
    uapi_uart_write(SU03T_UART_BUS, alert_cmd, 9, 0);
    printf("[VEST SU03T] 已发送跌倒报警+健康数据指令到su-03t: HR=%d, SYS=%d, DIA=%d, SpO2=%d\r\n", 
           heart_rate, systolic, diastolic, spo2);
}


void su03t_send_blood_pressure_alert(void)
{
    uint8_t alert_cmd[7] = {0xAA, 0x55, 0x07, 0x00, 0x00, 0x55, 0xAA};
    uapi_uart_write(SU03T_UART_BUS, alert_cmd, 7, 0);
    printf("[VEST SU03T] 已发送血压异常播报指令到su-03t\r\n");
}


void su03t_send_heart_rate_alert(void)
{
    uint8_t alert_cmd[6] = {0xAA, 0x55, 0x08, 0x00, 0x55, 0xAA};
    uapi_uart_write(SU03T_UART_BUS, alert_cmd, 6, 0);
    printf("[VEST SU03T] 已发送心率异常播报指令到su-03t\r\n");
}


void su03t_send_spo2_alert(void)
{
    uint8_t alert_cmd[6] = {0xAA, 0x55, 0x09, 0x00, 0x55, 0xAA};
    uapi_uart_write(SU03T_UART_BUS, alert_cmd, 6, 0);
    printf("[VEST SU03T] 已发送血氧异常播报指令到su-03t\r\n");
}


void su03t_update_health_data(uint8_t heart_rate, uint8_t systolic, uint8_t diastolic, uint8_t spo2)
{
    g_health_data.heart_rate = heart_rate;
    g_health_data.systolic = systolic;
    g_health_data.diastolic = diastolic;
    g_health_data.spo2 = spo2;
    g_health_data.data_available = true;
    
    printf("[SU03T] 健康数据已更新: HR=%d, SYS=%d, DIA=%d, SpO2=%d\n", 
           heart_rate, systolic, diastolic, spo2);
}


void su03t_send_health_data_response(uint8_t heart_rate, uint8_t systolic, uint8_t diastolic, uint8_t spo2)
{
    uint8_t response_cmd[9] = {0xAA, 0x55, 0x0A, heart_rate, systolic, diastolic, spo2, 0x55, 0xAA};
    uapi_uart_write(SU03T_UART_BUS, response_cmd, 9, 0);
    printf("[SU03T] 已发送健康数据响应: AA 55 0A %02X %02X %02X %02X 55 AA\n", 
           heart_rate, systolic, diastolic, spo2);
}


health_data_t* su03t_get_health_data(void)
{
    return &g_health_data;
}


void su03t_test_set_health_data(uint8_t heart_rate, uint8_t systolic, uint8_t diastolic, uint8_t spo2)
{
    printf("[SU03T] 测试函数：手动设置健康数据\n");
    su03t_update_health_data(heart_rate, systolic, diastolic, spo2);
    printf("[SU03T] 测试数据已设置完成\n");
} 