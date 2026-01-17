/*
 * Copyright (c) 2024 HiSilicon Technologies CO., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "pinctrl.h"
#include "pwm.h"
#include "tcxo.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "systick.h"
#include "watchdog.h"
#include "app_init.h"

#define PWM_CHANNEL 1
#define PWM_GROUP_ID 2
#define CONFIG_PWM_PIN 9
#define CONFIG_PWM_PIN_MODE 1
#define CONFIG_GPIO4_PIN_MODE 2
#define COUNT 10 // 通过计算舵机转到对应角度需要发送10个左右的波形
#define BSP_SG92R 2 //多级io口
#define BSP_SG492R 4 //多级io口
#define FREQ_TIME 20000
#define fan_an1 0
#define fan_an2 1
void pwm_init(void)
{
    pwm_config_t cfg_no_repeat = {20000,
                                  10000, // 高电平持续tick 时间 = tick * (1/32000000)
                                  0,     // 相位偏移位
                                  1,     // 发多少个波形
                                  true}; // 是否循环
    uapi_pin_set_mode(CONFIG_PWM_PIN, CONFIG_PWM_PIN_MODE);
    uapi_pwm_init();
    uapi_pwm_open(PWM_CHANNEL, &cfg_no_repeat);
    uapi_tcxo_delay_ms(1000); // 等待1000ms初始化完成
    uint8_t channel_id = PWM_CHANNEL;
    uapi_pwm_set_group(PWM_GROUP_ID, &channel_id, 1);
}

void pwm_task(char *beep_status)
{
    if (strcmp(beep_status, "ON") == 0) {
        uapi_pwm_start_group(PWM_GROUP_ID);
    } else if (strcmp(beep_status, "OFF") == 0) {
        uapi_pwm_stop_group(PWM_GROUP_ID);
    }
}
void SetAngle(unsigned int duty)
{
    unsigned int time = FREQ_TIME;

    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(duty);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(time - duty);
}

/* The steering gear is centered
 * 1、依据角度与脉冲的关系，设置高电平时间为1500微秒
 * 2、不断地发送信号，控制舵机居中
 */
void RegressMiddle(void)
{
    unsigned int angle = 1500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
}

/* Turn 90 degrees to the right of the steering gear
 * 1、依据角度与脉冲的关系，设置高电平时间为500微秒
 * 2、不断地发送信号，控制舵机向右旋转90度
 */
/*  Steering gear turn right */
void EngineTurnRight(void)
{
    unsigned int angle = 500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
}

/* Turn 90 degrees to the left of the steering gear
 * 1、依据角度与脉冲的关系，设置高电平时间为2500微秒
 * 2、不断地发送信号，控制舵机向左旋转90度
 */
/* Steering gear turn left */
void EngineTurnLeft(void)
{
    unsigned int angle = 2500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
}
void S92RInit(void)
{
    uapi_pin_set_mode(BSP_SG92R, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_SG92R, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG92R, GPIO_LEVEL_LOW);
}

void Sg92RTask(char *door_status)
{   
    unsigned int time = 200;
    S92RInit();
    
        uapi_watchdog_kick();
        /* 舵机归中 Steering gear centering */
        
        if (strcmp(door_status,"OFF")==0)
        {
            RegressMiddle();
            uapi_systick_delay_ms(time);
        }
        if(strcmp(door_status,"ON")==0)
        {
            EngineTurnRight();
            uapi_systick_delay_ms(time);
        }
}

void fan_init(void)
{
    uapi_pin_init();
    uapi_pin_set_mode(fan_an1,0);
    uapi_pin_set_mode(fan_an2,0);
    uapi_gpio_init();
    uapi_gpio_set_dir(fan_an1,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(fan_an2,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(fan_an1,GPIO_LEVEL_LOW);
    uapi_gpio_set_val(fan_an2,GPIO_LEVEL_LOW);
}
void fan_task(char *fan_status)
{
    if(strcmp(fan_status,"ON")==0)
    {
        uapi_gpio_set_val(fan_an1,GPIO_LEVEL_HIGH);
        uapi_gpio_set_val(fan_an2,GPIO_LEVEL_LOW);
    }
    else{
        uapi_gpio_set_val(fan_an1,GPIO_LEVEL_LOW);
        uapi_gpio_set_val(fan_an2,GPIO_LEVEL_LOW);
    }

}
void S92R4Init(void)
{
    uapi_pin_set_mode(BSP_SG492R, CONFIG_GPIO4_PIN_MODE );
    uapi_gpio_set_dir(BSP_SG492R, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_SG492R, GPIO_LEVEL_LOW);
}
void Set4Angle(unsigned int duty)
{
    unsigned int time = FREQ_TIME;

    uapi_gpio_set_val(BSP_SG492R, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(duty);
    uapi_gpio_set_val(BSP_SG492R, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(time - duty);
}
void RegressMiddle4(void)
{
    unsigned int angle = 1500;
    for (int i = 0; i < COUNT; i++) {
        Set4Angle(angle);
    }
}

/* Turn 90 degrees to the right of the steering gear
 * 1、依据角度与脉冲的关系，设置高电平时间为500微秒
 * 2、不断地发送信号，控制舵机向右旋转90度
 */
/*  Steering gear turn right */
void EngineTurnRight4(void)
{
    unsigned int angle = 500;
    for (int i = 0; i < COUNT; i++) {
        Set4Angle(angle);
    }
}

/* Turn 90 degrees to the left of the steering gear
 * 1、依据角度与脉冲的关系，设置高电平时间为2500微秒
 * 2、不断地发送信号，控制舵机向左旋转90度
 */
/* Steering gear turn left */
void EngineTurnLeft4(void)
{
    unsigned int angle = 2500;
    for (int i = 0; i < COUNT; i++) {
        Set4Angle(angle);
    }
}
void Sg92R4Task(char *door_status)
{   
    unsigned int time = 200;
    S92R4Init();
    
        uapi_watchdog_kick();
        /* 舵机归中 Steering gear centering */
        
        if (strcmp(door_status,"OFF")==0)
        {
            RegressMiddle4();
            uapi_systick_delay_ms(time);
        }
        if(strcmp(door_status,"ON")==0)
        {
            EngineTurnLeft4();
            uapi_systick_delay_ms(time);
        }
}