#ifndef bj_H
#define bj_H
#include "common_def.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "gpio.h"
#include "pinctrl.h"
#define speedmax 1
#define sppedmin 5
/*
#define IN1(a) uapi_gpio_set_val(0,a);
#define IN2(a) uapi_gpio_set_val(1,a);
#define IN3(a) uapi_gpio_set_val(2,a);
#define IN4(a) uapi_gpio_set_val(3,a);
*/
#define IN1_LR(a) uapi_gpio_set_val(0,a);
#define IN2_LR(a) uapi_gpio_set_val(1,a);
#define IN3_LR(a) uapi_gpio_set_val(2,a);
#define IN4_LR(a) uapi_gpio_set_val(3,a);

#define IN1_OF(a) uapi_gpio_set_val(11,a);
#define IN2_OF(a) uapi_gpio_set_val(12,a);
#define IN3_OF(a) uapi_gpio_set_val(13,a);
#define IN4_OF(a) uapi_gpio_set_val(14,a);
void bjinit(void);
void bjinit_on_off(void);
void bjinit_left_right(void);
void bjy_advance(uint8_t step,uint8_t dir,uint8_t angle,uint8_t sta);
void bj_init_driver_left(int step1);
void bj_init_driver_right(int step2);
void bj_init_driver_lr_right(int step3);
void bj_init_driver_lr_left(int step4);
void bj_init_driver_of_on(int step4);
void bj_init_driver_of_off(int step5);
#endif


/*step motor run输出一个数据给ULN2083从而实现向步进电机发送一个脉冲步进角为5.625/64度，
如果需要转动一圈，
那么需要360/5.625*64=4096个脉冲信号假如需要转动90度，
需要的脉冲数=90*4096/360=1024脉冲信号。
如果任意角度对应多少脉冲呢?脉冲=angle*64/(8*5.625)正好对应下面计算公式(64*angle/45)*8，
这个angle就是转动90度，45表示5.625*8，8代表8个脉冲，
for循环。step:指定步进控制节拍，
可选值4或8
dir:方向选择，1:顺时针,8:逆时针
speed:速度1-5
angle:角度选择0-360
sta:电机运行状态，1启动，0停止
*/
/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022. All rights reserved.
 *
 * Description: BT GATT Client Moudle.
 */

/**
 * @defgroup bluetooth_bts_hid_server HID SERVER API
 * @ingroup
 * @{
 */

