#ifndef motor_control_H
#define motor_control_H

#include "pinctrl.h"
#include "common_def.h"
#include "pwm.h"

#define routine  1000
#define Motor4 GPIO_04
#define Motor5 GPIO_05
#define Motor6 GPIO_06
#define PWM_PIN_MODE               1//都是复用模式为1
#define PWM4_CHANNEL                4//推球的电机
#define PWM4_GROUP_ID               4//推球的电机
#define PWM5_CHANNEL                5//发球的电机5
#define PWM6_CHANNEL                6//发球的电机6 
#define PWM5_GROUP_ID               5//发球的电机5
#define PWM6_GROUP_ID               6//发球的电机6

// #define TEST_MAX_TIMES             5
// #define DALAY_MS                   100
// #define TEST_TCXO_DELAY_1000MS     1000


extern pwm_config_t Motor4_pwm ;
extern pwm_config_t Motor5_pwm ;
extern pwm_config_t Motor6_pwm ;
//电机的初始化
void Motor4_Init(void);
void Motor5_Init(void);
void Motor6_Init(void);


//任意角度设置
errcode_t MotorSetSpeed(uint8_t channel, unsigned int speed);


#endif

