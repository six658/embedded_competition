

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


#define MAX_DEVICE_COUNT 8  

#define UART_TASK_STACK_SIZE 0x1000
#define UART_TASK_PRIORITY   25
#define UART_BUF_SIZE        32


#define CMD_MEASURE_TEMP   0x01
#define CMD_MEASURE_BP     0x02
#define CMD_MEASURE_HR     0x03
#define CMD_MEASURE_SPO2   0x04
#define CMD_ALL_DATA       0x05


#define CMD_DEVICE_REPORT  0x06
#define CMD_MULTI_SUMMARY  0x07
#define CMD_DEVICE_STATUS  0x08


#define CMD_SLE_HEALTH_DATA 0x0A


const uint8_t UART_MSG_HEAD[2] = {0xAA, 0x55};
const uint8_t UART_MSG_FOOT[2] = {0x55, 0xAA};


#define SU03T_UART_BUS      UART_BUS_1
#define SU03T_BAUD_RATE     115200
#define SU03T_DATA_BITS     UART_DATA_BIT_8
#define SU03T_STOP_BITS     UART_STOP_BIT_1
#define SU03T_PARITY        UART_PARITY_NONE
#define SU03T_TX_PIN        GPIO_15
#define SU03T_RX_PIN        GPIO_16


extern health_data_t g_display_health_data[MAX_DEVICE_COUNT];
extern bool g_data_updated[MAX_DEVICE_COUNT];
extern uint8_t g_current_display_device;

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

    
    health_data_t *current_data = &g_display_health_data[g_current_display_device];

    switch (cmd) {
        case CMD_MEASURE_TEMP: 
            tx_buf[3] = 0;
            tx_len = 6;
            break;
        case CMD_MEASURE_BP: { 
            
            uint8_t bp_systolic = 0;
            if (current_data->systolic >= 60 && current_data->systolic <= 180) {
                bp_systolic = current_data->systolic;
            } else if (current_data->systolic > 0) {
                
                bp_systolic = (current_data->systolic > 180) ? 180 : 60;
            }
            tx_buf[3] = bp_systolic;
            tx_len = 6;
            printf("SU03T: 血压数据 - SYS:%d(原始:%d)\n", bp_systolic, current_data->systolic);
            break;
        }
        case CMD_MEASURE_HR:
            tx_buf[3] = current_data->heart_rate;
            tx_len = 6;
            break;
        case CMD_MEASURE_SPO2:
            tx_buf[3] = current_data->spo2;
            tx_len = 6;
            break;
        case CMD_ALL_DATA: {
            
            uint8_t all_hr = (current_data->heart_rate > 0 && current_data->heart_rate <= 200) ? 
                            current_data->heart_rate : 0;
            
            
            uint8_t all_sys = 0;
            if (current_data->systolic >= 60 && current_data->systolic <= 180) {
                all_sys = current_data->systolic;
            } else if (current_data->systolic > 0) {
                all_sys = (current_data->systolic > 180) ? 180 : 60;
            }
            
            uint8_t all_dia = 0;
            if (current_data->diastolic >= 40 && current_data->diastolic <= 120) {
                all_dia = current_data->diastolic;
            } else if (current_data->diastolic > 0) {
                all_dia = (current_data->diastolic > 120) ? 120 : 40;
            }
            
            uint8_t all_spo2 = (current_data->spo2 > 0 && current_data->spo2 <= 100) ? 
                              current_data->spo2 : 0;
            
            tx_buf[3] = all_hr;
            tx_buf[4] = all_sys;
            tx_buf[5] = all_dia;
            tx_buf[6] = all_spo2;
            tx_len = 9;
            printf("SU03T: 全部数据 - HR:%d, SYS:%d(原始:%d), DIA:%d(原始:%d), SpO2:%d\n", 
                   all_hr, all_sys, current_data->systolic, all_dia, current_data->diastolic, all_spo2);
            break;
        }
        case CMD_SLE_HEALTH_DATA: {
            
            
            uint8_t heart_rate = (current_data->heart_rate > 0 && current_data->heart_rate <= 200) ? 
                                current_data->heart_rate : 0;
            
            
            
            uint8_t systolic = 0;
            if (current_data->systolic >= 60 && current_data->systolic <= 180) {
                systolic = current_data->systolic;
            } else if (current_data->systolic > 0) {
                
                systolic = (current_data->systolic > 180) ? 180 : 60;
            }
            
            uint8_t diastolic = 0;
            if (current_data->diastolic >= 40 && current_data->diastolic <= 120) {
                diastolic = current_data->diastolic;
            } else if (current_data->diastolic > 0) {
                
                diastolic = (current_data->diastolic > 120) ? 120 : 40;
            }
            
            uint8_t spo2 = (current_data->spo2 > 0 && current_data->spo2 <= 100) ? 
                          current_data->spo2 : 0;
            
            tx_buf[3] = heart_rate;    
            tx_buf[4] = systolic;      
            tx_buf[5] = diastolic;     
            tx_buf[6] = spo2;          
            tx_len = 9;
            
            
            printf("SU03T: SLE健康数据 - HR:%d, SYS:%d(原始:%d), DIA:%d(原始:%d), SpO2:%d\n", 
                   heart_rate, systolic, current_data->systolic, diastolic, current_data->diastolic, spo2);
            break;
        }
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
    printf("SU03T: Sent response for cmd 0x%02X, device %d data\n", cmd, g_current_display_device);
    uart_rx_len = 0; 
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


void su03t_send_device_health_report(uint8_t device_id, uint8_t heart_rate, uint8_t systolic, uint8_t diastolic, uint8_t spo2)
{
    uint8_t report_cmd[10] = {0xAA, 0x55, CMD_DEVICE_REPORT, device_id, heart_rate, systolic, diastolic, spo2, 0x55, 0xAA};
    uapi_uart_write(SU03T_UART_BUS, report_cmd, 10, 0);
    printf("[su03t_uart] 已发送设备%d健康数据播报指令: HR=%d, SYS=%d, DIA=%d, SpO2=%d\r\n", 
           device_id, heart_rate, systolic, diastolic, spo2);
}


void su03t_send_multi_device_summary(uint8_t connected_count)
{
    uint8_t summary_cmd[7] = {0xAA, 0x55, CMD_MULTI_SUMMARY, connected_count, 0x00, 0x55, 0xAA};
    uapi_uart_write(SU03T_UART_BUS, summary_cmd, 7, 0);
    printf("[su03t_uart] 已发送多设备汇总播报指令: 连接设备数量=%d\r\n", connected_count);
}


void su03t_send_device_connection_status(uint8_t device_id, bool is_connected)
{
    uint8_t status_cmd[8] = {0xAA, 0x55, CMD_DEVICE_STATUS, device_id, is_connected ? 0x01 : 0x00, 0x00, 0x55, 0xAA};
    uapi_uart_write(SU03T_UART_BUS, status_cmd, 8, 0);
    printf("[su03t_uart] 已发送设备%d连接状态通知: %s\r\n", 
           device_id, is_connected ? "已连接" : "已断开");
}


void su03t_send_blood_pressure_alert(void)
{
    uint8_t alert_cmd[7] = {0xAA, 0x55, 0x07, 0x00, 0x00, 0x55, 0xAA};
    uapi_uart_write(SU03T_UART_BUS, alert_cmd, 7, 0);
    printf("[su03t_uart] 已发送血压异常播报指令到su-03t\r\n");
}


void su03t_send_heart_rate_alert(void)
{
    uint8_t alert_cmd[6] = {0xAA, 0x55, 0x08, 0x00, 0x55, 0xAA};
    uapi_uart_write(SU03T_UART_BUS, alert_cmd, 6, 0);
    printf("[su03t_uart] 已发送心率异常播报指令到su-03t\r\n");
}


void su03t_send_spo2_alert(void)
{
    uint8_t alert_cmd[6] = {0xAA, 0x55, 0x09, 0x00, 0x55, 0xAA};
    uapi_uart_write(SU03T_UART_BUS, alert_cmd, 6, 0);
    printf("[su03t_uart] 已发送血氧异常播报指令到su-03t\r\n");
} 