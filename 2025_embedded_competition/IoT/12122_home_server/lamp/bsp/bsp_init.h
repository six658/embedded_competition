#ifndef UART_BSPINIT_H
#define UART_BSPINIT_H
#include "osal_debug.h"
#include "osal_task.h"
#include "securec.h"
#include "gpio.h"
#include "pinctrl.h"
#include "uart.h"
#include "osal_addr.h"
#include "osal_wait.h"
#include "hal_bsp_ssd1306.h"
#include "mqtt.h"
/* 通用io */
#define USER_LED GPIO_13
#define USER_BEEP GPIO_10
#define KEY GPIO_03 // 指纹模块触摸检测按键

// 串口相关定义
#define UART_ID UART_BUS_2
#define CONFIG_UART_TXD_PIN 8
#define CONFIG_UART_RXD_PIN 7
#define CONFIG_UART_PIN_MODE 2

// 串口接收缓冲区结构体
typedef struct {
    uint8_t recv[50];
    uint8_t recv_len;
    uint8_t recv_flag;
} uart_recv;

void user_led_init(void);
void KEY_Init(void);
void switch_rgb_mode(Lamp_Status_t mode);

// 串口相关函数声明
void app_uart_init_config(void);
void uart_send_buff(uint8_t *buff, uint16_t len);
void lamp_control_data(uint8_t *pstr);
void uart_read_handler(const void *buffer, uint16_t length, bool error);
#endif