#ifndef UART_BSPINIT_H
#define UART_BSPINIT_H
#include "osal_debug.h"
#include "osal_task.h"
#include "securec.h"
#include "pinctrl.h"
#include "gpio.h"
#include "uart.h"
#include "osal_addr.h"
#include "osal_wait.h"
#include "hal_bsp_ssd1306.h"
#include "mqtt.h"  
/* 通用io */
#define USER_LED GPIO_13
#define USER_BEEP GPIO_10
#define USER_FAN GPIO_15  
typedef struct {
    uint8_t recv[50];
    uint8_t recv_len;
    uint8_t recv_flag;
} uart_recv;
extern uart_recv uart2_recv;
extern char oledShowBuff[50];
void user_led_init(void);
void user_beep_init(void);
void set_buzzer(uint8_t status);
void user_fan_init(void);
void set_fan(uint8_t status);
#endif