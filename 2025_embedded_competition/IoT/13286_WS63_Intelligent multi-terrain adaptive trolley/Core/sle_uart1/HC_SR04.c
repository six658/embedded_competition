/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: Timer Sample Source with HCSR04 Driver. \n
 *
 * History: \n
 * 2023-07-18, Create file. \n
 * 2023-12-01, Add HCSR04 Ultrasonic Sensor Driver. \n
 */
#include "common_def.h"
#include "soc_osal.h"
#include "timer.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "tcxo.h"
#include "chip_core_irq.h"
#include "pinctrl.h"
#include "stdbool.h"
#include "gpio.h"
#include <pinctrl_porting.h>
#include "HC_SR04.h"
#include "MPU6050.h"
#include "uart.h"


#define TIMER_TASK_STACK_SIZE       0x1000
#define HCSR04_TASK_STACK_SIZE      0x1000
#define TIMER_TASK_PRIO             (osPriority_t)(17)
#define HCSR04_TASK_PRIO            (osPriority_t)(16)
#define TIMER_TIMERS_NUM            3
#define TIMER_TIMERS_MAX_NUM        4
#define TIMER_INDEX                 1
#define TIMER_PRIO                  1
#define TIMER_DELAY_INT             5
#define TIMER1_DELAY_1000US         100000
#define TIMER2_DELAY_2000US         20000
#define TIMER3_DELAY_3000US         50000
#define TIMER4_DELAY_4000US         4000
#define TIMER_MS_2_US               1000

// HCSR04 超声波传感器引脚配置（使用led_setval的引脚编号）
#define TRIG_PIN                    0   // 触发引脚编号
#define ECHO_PIN                    1   // 回波引脚编号

// 测量参数
#define TRIG_PULSE_DURATION_US      15   // 触发脉冲持续时间(us)
#define MEASURE_TIMEOUT_MS          50   // 测量超时时间(ms)
#define SOUND_SPEED_CM_PER_US       0.034 // 声速(cm/us)
#define MEASURE_INTERVAL_MS         500  // 测量间隔(ms)

extern SensorData data8;

typedef struct timer_info {
    uint32_t start_time;
    uint32_t end_time;
    uint32_t delay_time;
} timer_info_t;

static uint32_t g_timer_int_count = 0;
uint8_t Distance_Danger_Flag=0;
static timer_info_t g_timers_info[TIMER_TIMERS_MAX_NUM] = {
    {0, 0, TIMER1_DELAY_1000US},
    {0, 0, TIMER2_DELAY_2000US},
    {0, 0, TIMER3_DELAY_3000US},
    {0, 0, TIMER4_DELAY_4000US}
};
timer_handle_t timer_index[TIMER_TIMERS_NUM] = { 0 };


void led_setMoed1(char Num)
{
    uapi_pin_set_mode(Num, HAL_PIO_FUNC_GPIO);    //设置引脚复用模式为GPIO
    uapi_gpio_set_dir(Num, GPIO_DIRECTION_OUTPUT);//设置GPIO方向为输出方向
}

void led_setval(char Num,bool state)
{
    uapi_gpio_set_val(Num, state);
}

void led_SetMode2(char Num)
{
    uapi_pin_set_mode(Num, HAL_PIO_FUNC_GPIO);    //设置引脚复用模式为GPIO
    uapi_gpio_set_dir(Num, GPIO_DIRECTION_INPUT);
}

uint8_t led_getval(char Num)
{
    return uapi_gpio_get_val(Num);
}

uint8_t HC_SR04_GetDistance(void)
{
        uint32_t start_time, end_time, timeout;
        uint32_t duration_us;
        uint32_t distance_cm;
        uint8_t level=0;
        // 发送触发脉冲
        led_setval(TRIG_PIN, 1);  // 拉高TRIG引脚
        osal_udelay(TRIG_PULSE_DURATION_US);
        led_setval(TRIG_PIN, 0);  // 拉低TRIG引脚
        
        // 等待回波信号变高
        timeout = uapi_tcxo_get_us() + (MEASURE_TIMEOUT_MS*1000);
        while (led_getval(ECHO_PIN) == 0) {  // 读取ECHO引脚状态
            if (uapi_tcxo_get_us() > timeout) {
                osal_printk("Echo timeout (low)\r\n");
                goto next_measure;
            }
        }
        start_time = uapi_tcxo_get_us();
        
        // 等待回波信号变低
        timeout = uapi_tcxo_get_us() + (MEASURE_TIMEOUT_MS*1000);
        while (led_getval(ECHO_PIN) == 1) {  // 读取ECHO引脚状态
            if (uapi_tcxo_get_us() > timeout) {
                osal_printk("Echo timeout (high)\r\n");
                goto next_measure;
            }
        }
        end_time = uapi_tcxo_get_us();
        
        // 计算距离 (cm)
        duration_us = (end_time - start_time);
        distance_cm = (duration_us + 15) / 58;
        osal_printk("Distance: %dcm\n", distance_cm);
        if(duration_us>1500)
            level=1;
        else
            level=0;
next_measure:
return level;
}

/* Timed task callback function list. */
static void timer_timeout_callback(uintptr_t data)
{
    if(data==0)
    {
        Distance_Danger_Flag=HC_SR04_GetDistance();
        
    }
    if(data==1)
    {
        MPU6050_GetData(&data8);
        // uapi_uart_write(2, (uint8_t*)data8.yaw, strlen(data8.yaw), 50);
    }
    if(data==2)
    {
        uapi_uart_write(2, (uint8_t*)data8.yaw, strlen(data8.yaw), 50);
        osal_printk("###YAW : %s\r\n",data8.yaw);
    }
    uapi_timer_start(timer_index[data], g_timers_info[data].delay_time, timer_timeout_callback, data);
}

void timer_task(void)
{

    // 初始化GPIO - 使用led_setval
    led_setMoed1(TRIG_PIN);  // 初始化TRIG引脚并拉低
    led_SetMode2(ECHO_PIN);
    osal_printk("HCSR04 Ultrasonic Sensor Driver Started\r\n");

    uapi_timer_init();
    uapi_timer_adapter(TIMER_INDEX, TIMER_1_IRQN, TIMER_PRIO);
    for (uint32_t i = 0; i < TIMER_TIMERS_NUM; i++) {
        uapi_timer_create(TIMER_INDEX, &timer_index[i]);
        g_timers_info[i].start_time = uapi_tcxo_get_ms();
        uapi_timer_start(timer_index[i], g_timers_info[i].delay_time, timer_timeout_callback, i);
        osal_msleep(TIMER_DELAY_INT);
    }
}
