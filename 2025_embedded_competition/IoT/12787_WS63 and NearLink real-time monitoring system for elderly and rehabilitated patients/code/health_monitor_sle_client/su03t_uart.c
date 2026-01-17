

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
#include "sle_client.h" 

#define UART_TASK_STACK_SIZE 0x1000
#define UART_TASK_PRIORITY   25
#define UART_BUF_SIZE        32


#define CMD_MEASURE_TEMP   0x01
#define CMD_MEASURE_BP     0x02
#define CMD_MEASURE_HR     0x03
#define CMD_MEASURE_SPO2   0x04
#define CMD_ALL_DATA       0x05


const uint8_t UART_MSG_HEAD[2] = {0xAA, 0x55};
const uint8_t UART_MSG_FOOT[2] = {0x55, 0xAA};


#define SU03T_UART_BUS      UART_BUS_1
#define SU03T_BAUD_RATE     115200
#define SU03T_DATA_BITS     UART_DATA_BIT_8
#define SU03T_STOP_BITS     UART_STOP_BIT_1
#define SU03T_PARITY        UART_PARITY_NONE
#define SU03T_TX_PIN        GPIO_15
#define SU03T_RX_PIN        GPIO_16


extern health_data_t g_display_health_data;
extern bool g_data_updated; 

static osThreadId_t g_su03t_uart_task_id = NULL;


static uint8_t uart_rx_buf[UART_BUF_SIZE];
static volatile int uart_rx_len = 0;

static uart_buffer_config_t uart_buffer_config = {
    .rx_buffer = uart_rx_buf,
    .rx_buffer_size = UART_BUF_SIZE
};


static void uart_rx_callback(const void *buffer, uint16_t length, bool error)
{
    if (error || buffer == NULL || length == 0) {
        printf("UART RX Error: error=%d, buffer=%p, length=%d\n", error, buffer, length);
        return;
    }

    if (length <= UART_BUF_SIZE) {
        if (memcpy_s(uart_rx_buf, UART_BUF_SIZE, buffer, length) == EOK) {
            uart_rx_len = length;
        }
    } else {
        printf("UART RX data too long: %d > %d\n", length, UART_BUF_SIZE);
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

static void process_uart_cmd(void)
{
    if (uart_rx_len < 6) return;
    if (uart_rx_buf[0] != UART_MSG_HEAD[0] || uart_rx_buf[1] != UART_MSG_HEAD[1]) return;
    if (uart_rx_buf[uart_rx_len-2] != UART_MSG_FOOT[0] || uart_rx_buf[uart_rx_len-1] != UART_MSG_FOOT[1]) return;

    uint8_t cmd = uart_rx_buf[2];
    uint8_t tx_buf[9]; 
    uint16_t tx_len = 0;

    tx_buf[0] = UART_MSG_HEAD[0];
    tx_buf[1] = UART_MSG_HEAD[1];
    tx_buf[2] = cmd;

    switch (cmd) {
        case CMD_MEASURE_TEMP: 
            tx_buf[3] = 0;
            tx_len = 6;
            break;
        case CMD_MEASURE_BP: 
            tx_buf[3] = g_display_health_data.systolic;
            tx_len = 6;
            break;
        case CMD_MEASURE_HR:
            tx_buf[3] = g_display_health_data.heart_rate;
            tx_len = 6;
            break;
        case CMD_MEASURE_SPO2:
            tx_buf[3] = g_display_health_data.spo2;
            tx_len = 6;
            break;
        case CMD_ALL_DATA:
            tx_buf[3] = g_display_health_data.heart_rate;
            tx_buf[4] = g_display_health_data.systolic;
            tx_buf[5] = g_display_health_data.diastolic;
            tx_buf[6] = g_display_health_data.spo2;
            tx_len = 9;
            break;
        default:
            printf("Unknown command: 0x%02X\n", cmd);
            uart_rx_len = 0;
            return;
    }
    
    if (tx_len == 6) {
        tx_buf[4] = UART_MSG_FOOT[0];
        tx_buf[5] = UART_MSG_FOOT[1];
    } else if (tx_len == 9) {
        tx_buf[7] = UART_MSG_FOOT[0];
        tx_buf[8] = UART_MSG_FOOT[1];
    }

    uapi_uart_write(SU03T_UART_BUS, tx_buf, tx_len, 0);
    uart_rx_len = 0; 
}


static void su03t_uart_task(void *argument)
{
    (void)argument;

    if (su03t_uart_init() != 0) {
        printf("SU03T UART initialization failed. Task will exit.\n");
        return;
    }

    while (1) {
        if (uart_rx_len > 0) {
            process_uart_cmd();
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
    printf("[su03t_uart] 已发送跌倒提醒指令到su-03t\r\n");
}


void su03t_send_fall_alert_with_data(uint8_t heart_rate, uint8_t systolic, uint8_t diastolic, uint8_t spo2)
{
    uint8_t alert_cmd[9] = {0xAA, 0x55, 0x05, heart_rate, systolic, diastolic, spo2, 0x55, 0xAA};
    uapi_uart_write(SU03T_UART_BUS, alert_cmd, 9, 0);
    printf("[su03t_uart] 已发送跌倒报警+健康数据指令到su-03t: HR=%d, SYS=%d, DIA=%d, SpO2=%d\r\n", heart_rate, systolic, diastolic, spo2);
} 