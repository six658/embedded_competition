
#include "stdio.h"
#include "pinctrl.h"             // 引入引脚控制头文件
#include "tcxo.h"                // 引入TCXO相关头文件
#include "pwm.h"                 // 引入PWM控制头文件
#include "gpio.h"
#include "sle_init.h"
#include "mqtt_user.h"

#ifndef DC_MOTOR_H
#define DC_MOTOR_H

#define BREATH_DELAY_MS 50                  // 定义延时时间

#define PWM_GPIO_0   0                          // 定义PWM信号的GPIO引脚
#define PWM_GPIO_1   1                         // 定义PWM信号的GPIO引脚
#define PWM_PIN_MODE 1                      // 定义引脚模式为PWM模式
#define PWM_CHANNEL0 0                       // 定义PWM使用的通道
#define PWM_CHANNEL1 1                       // 定义PWM使用的通道
#define PWM_GROUP_ID 0                      // 定义PWM组的ID

#define DC_Motor_Speed 50                   //初始转速

#define DC_Motor_Speed_Max 100              //最大转速



void PWM_Init(void);
void Rest_GPIO_Init(void);
void Motor_Speed_Run0(uint8_t Speed);
void Motor_Speed_Run1(uint8_t speed);





#endif