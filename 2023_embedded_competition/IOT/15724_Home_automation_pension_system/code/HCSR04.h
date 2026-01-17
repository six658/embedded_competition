#ifndef __HCSR04_H__
#define __HCSR04_H__

#include "ohos_init.h"
#include "cmsis_os2.h"

/**********************超声波引脚定义****************/
#define HCS1_TRIG_GPIO WIFI_IOT_GPIO_IDX_7
#define HCS2_TRIG_GPIO WIFI_IOT_GPIO_IDX_9
#define HCS3_TRIG_GPIO WIFI_IOT_GPIO_IDX_10
#define HCS4_TRIG_GPIO WIFI_IOT_GPIO_IDX_2

#define HCS1_ECHO_GPIO WIFI_IOT_GPIO_IDX_8
#define HCS2_ECHO_GPIO WIFI_IOT_GPIO_IDX_2
#define HCS3_ECHO_GPIO WIFI_IOT_GPIO_IDX_4
#define HCS4_ECHO_GPIO WIFI_IOT_GPIO_IDX_14

#define Trig1_H GpioSetOutputVal(HCS1_TRIG_GPIO, 1)
#define Trig1_L GpioSetOutputVal(HCS1_TRIG_GPIO, 0)
#define Trig2_H GpioSetOutputVal(HCS2_TRIG_GPIO, 1)
#define Trig2_L GpioSetOutputVal(HCS2_TRIG_GPIO, 0)
#define Trig3_H GpioSetOutputVal(HCS3_TRIG_GPIO, 1)
#define Trig3_L GpioSetOutputVal(HCS3_TRIG_GPIO, 0)
#define Trig4_H GpioSetOutputVal(HCS4_TRIG_GPIO, 1)
#define Trig4_L GpioSetOutputVal(HCS4_TRIG_GPIO, 0)

#define DANGER_DISTANCE 10     //发出警报的最小距离
#define BLUETOOTH_ORDER "BLOCK" //报警发出B字符串
#define MPU6050_ORDER "F" //报警发出B字符串

/*************************超声波1*****************/
#define HCS1_TASK_name "HCS1_TASK"
#define HCS1_TASK_attr_bits 0U
#define HCS1_TASK_cb_mem NULL
#define HCS1_TASK_cb_size 0U
#define HCS1_TASK_stack_mem NULL
#define HCS1_TASK_stack_size 1024 * 4
#define HCS1_TASK_priority 15
void HCS1_TASK(void *argument);

/*************************超声波2*****************/
#define HCS2_TASK_name "HCS2_TASK"
#define HCS2_TASK_attr_bits 0U
#define HCS2_TASK_cb_mem NULL
#define HCS2_TASK_cb_size 0U
#define HCS2_TASK_stack_mem NULL
#define HCS2_TASK_stack_size 1024 * 4
#define HCS2_TASK_priority 14
void HCS2_TASK(void *argument);

/*************************超声波3*****************/
#define HCS3_TASK_name "HCS3_TASK"
#define HCS3_TASK_attr_bits 0U
#define HCS3_TASK_cb_mem NULL
#define HCS3_TASK_cb_size 0U
#define HCS3_TASK_stack_mem NULL
#define HCS3_TASK_stack_size 1024 * 4
#define HCS3_TASK_priority 13
void HCS3_TASK(void *argument);

/*************************超声波4*****************/
#define HCS4_TASK_name "HCS4_TASK"
#define HCS4_TASK_attr_bits 0U
#define HCS4_TASK_cb_mem NULL
#define HCS4_TASK_cb_size 0U
#define HCS4_TASK_stack_mem NULL
#define HCS4_TASK_stack_size 1024 * 4
#define HCS4_TASK_priority 12
void HCS4_TASK(void *argument);

/*************************计算距离*****************/
#define GET_DISTANCE_TASK_name "GET_DISTANCE_TSAK"
#define GET_DISTANCE_TASK_attr_bits 0U
#define GET_DISTANCE_TASK_cb_mem NULL
#define GET_DISTANCE_TASK_cb_size 0U
#define GET_DISTANCE_TASK_stack_mem NULL
#define GET_DISTANCE_TASK_stack_size 1024 * 4
#define GET_DISTANCE_TASK_priority 11
void GET_DISTANCE_TSAK(void *argument);

//事件
#define FLAGS_MSK1 0x00000001U
#define FLAGS_MSK2 0x00000001U
#define FLAGS_MSK3 0x00000001U
#define FLAGS_MSK4 0x00000001U

#endif