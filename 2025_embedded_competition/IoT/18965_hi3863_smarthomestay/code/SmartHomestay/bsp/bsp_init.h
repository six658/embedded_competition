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
#include "hal_bsp_ssd1306.h"
#include "pwm.h"

/* 通用IO定义 */
#define USER_LED GPIO_14
#define USER_BEEP GPIO_10
#define KEY GPIO_03 // 指纹模块触摸检测按键
#define USER_PWM0 GPIO_11
#define USER_PWM1 GPIO_05
#define USER_PWM2 GPIO_06
#define PWM2_CHANNEL 2

#define PWM1_CHANNEL 1
#define PWM0_CHANNEL 3
void user_led_init(void);
void user_beep_init(void);

void KEY_Init(void);
// void lcd_display(void);
void oled_show(void);

typedef struct {
    uint8_t recv[512];
    uint16_t recv_len;
    uint8_t recv_flag;
} uart_recv;
extern uart_recv uart2_recv;
#endif

/* 项目功能开关 */
#define smartTemp 0            // 智能温度计
#define smartFarm 0            // 智慧农业项目
#define smartSecurityDefense 1 // 智慧安防报警
#define ReversingRadar 0       // 倒车雷达

/* 全局变量声明 */
extern unsigned char bmp_16X32_number[10][64];
extern unsigned char bmp_8X16_number[10][16];
extern unsigned char bmp_16X16_dian[32];
extern float temperature;
extern float humidity;
// typedef struct {
//     uint8_t recv[512];
//     uint16_t recv_len;
//     uint8_t recv_flag;
// } uart_recv;
// extern uart_recv uart2_recv;

/* 智能温度计模块 */
#if defined(smartTemp) && smartTemp
typedef struct {
    float temperature;
    float humidity;
    uint8_t fan;
    uint8_t people;
    uint8_t beep;
    float pressure;
    uint8_t lamp;
} system_value_t;

// typedef struct {
//     uint8_t recv[512];
//     uint16_t recv_len;
//     uint8_t recv_flag;
// } uart_recv;

// OLED显示常量
#define OLED_TEXT16_COLUMN_0 0
#define OLED_TEXT16_LINE_0 0
#define OLED_TEXT16_LINE_1 1
#define TEXT_SIZE_16 16

// 全局变量声明
extern system_value_t systemValue;
extern float temperature;
extern float humidity;
extern uint8_t fan;
extern uint8_t people;
extern uint8_t beep;
extern float pressure;
extern uint8_t lamp;

// 初始化函数声明
void user_led_init(void);
void user_beep_init(void);
void oled_show(void);
void app_uart_init_config(void);
void KEY_Init(void);
#endif // smartTemp

/* 智能安防模块 */
#if defined(smartSecurityDefense) && smartSecurityDefense
extern unsigned char bmp_32X32_BaoJing[128];
extern unsigned char bmp_32X32_No_BaoJing[128];
extern unsigned char bmp_32X32_Body[128];
extern unsigned char bmp_32X32_No_Body[128];
extern unsigned char bmp_16X16_baifenhao[32];
extern unsigned char bmp_16X16_lampoff[32];
extern unsigned char bmp_32X32_lampon[128];
#endif // smartSecurityDefense

/* 倒车雷达模块 */
#if defined(ReversingRadar) && ReversingRadar
extern unsigned char bmp_32X32_cm[128];
#endif // ReversingRadar

/* 智慧农业模块 */
#if defined(smartFarm) && smartFarm
extern unsigned char bmp_48X48_fan_gif[4][288];
extern unsigned char bmp_16X16_baifenhao[32];
#endif // smartFarm

/* 智能温度计专用资源 */
#if defined(smartTemp) && smartTemp
extern unsigned char bmp_16X16_sheShiDu[32];
extern unsigned char bmp_16X16_baifenhao[32];
extern unsigned char bmp_48X48_1_mi_yan_xiao[288];
extern unsigned char bmp_48X48_2_wei_xiao[288];
extern unsigned char bmp_48X48_3_wu_biao_qing[288];
extern unsigned char bmp_48X48_4_nan_guo[288];
extern unsigned char bmp_48X48_5_ku_qi[288];
#endif // smartTemp

/* 硬件初始化函数声明 */
void user_led_init(void);
void user_beep_init(void);
void oled_show(void);
void app_uart_init_config(void);
void KEY_Init(void);
extern uint8_t pwm_flag;
extern pwm_config_t PWM_LOW;
extern pwm_config_t PWM_HIGH;
void user_pwm_init(void);
