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
#include "bsp_ili9341_4line.h"
#include "bsp_ft6336.h"
#include "font.h"
#include "osal_msgqueue.h"
#include "pwm.h"
#include "tcxo.h"
#include "stdio.h"
#include "hal_bsp_bmps.h"
#include "pinctrl_porting.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"

typedef struct {
    uint8_t recv[50];
    uint8_t recv_len;
    uint8_t recv_flag;
} voice_uart_recv;



#define DEIVER_BOARD 0

/* 通用io */
#define USER_LED GPIO_13    // 板载led
#define USER_BEEP GPIO_10   // 板载蜂鸣器
#define KEY GPIO_03 // 按键
#define FINGER_KEY GPIO_00  // 指纹模块触摸检测按键
#define FINGER_LOCK GPIO_02 // 指纹模块锁（led代替）
#define UART_ID UART_BUS_0
#define USER_FIRE    12//火焰传感器
#define USER_PWM2    2 //GPIO1 舵机
#define PWM2_CHANNEL 2


void fire_senor_init(void);
void user_led_init(void);
void user_beep_init(void);
void KEY_Init(void);
void lcd_display(void);
void user_pwm_init(void);
void senor_state_Parse(char *str);
void voice_control_data(uint8_t *pstr);
void recv_uart_hex(void);
uint32_t uart_send_buff(uint8_t *str, uint16_t len);



extern voice_uart_recv voice_uart2_recv;
extern pwm_config_t PWM1_Level0;
extern pwm_config_t PWM1_Level1;
extern pwm_config_t PWM1_Level2;
extern pwm_config_t PWM1_Level3;
extern uint8_t cmd[6];
extern uint8_t come_home;
 #endif





        
        