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
#include "mqtt.h"
/* 通用io */
#define DEIVER_BOARD 1
#define USER_LED GPIO_02
#define USER_BEEP GPIO_01
#define USER_FAN1 GPIO_03
#define USER_FAN2 GPIO_10
#define KEY GPIO_04 // 指纹模块触摸检测按键
#define UART_ID UART_BUS_2
void user_led_init(void);
void user_beep_init(void);
void user_fan_init(void);
void KEY_Init(void);
void LED_ON(void);
void LED_OFF(void);
void BEEP_ON(void);
void BEEP_OFF(void);
void FAN1_ON(void);
void FAN1_OFF(void);
void FAN2_ON(void);
void FAN2_OFF(void);

typedef struct {
    uint8_t recv[50];
    uint8_t recv_len;
    uint8_t recv_flag;
} uart_recv;
extern uart_recv uart2_recv;
void app_uart_init_config(void);
uint32_t uart_send_buff(uint8_t *str, uint16_t len);
void recv_uart_hex(void);
#endif