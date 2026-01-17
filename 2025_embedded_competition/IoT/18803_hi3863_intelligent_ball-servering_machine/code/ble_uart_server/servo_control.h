#ifndef servo_control_H
#define servo_control_H

#include "pinctrl.h"
#include "common_def.h"
#include "pwm.h"
// #define COUNT 20 // 通过计算舵机转到对应角度需要发送10个左右的波形



#define COUNT 20 // 通过计算舵机转到对应角度需要发送10个左右的波形
#define FREQ_TIME 20000
#define HAL_PIO_FUNC_GPIO PIN_MODE_0
#define Servo0            GPIO_00  //底部舵机的
#define Servo1            GPIO_01  //左侧舵机的
#define Servo2            GPIO_02  //右侧舵机的
#define Servo3            GPIO_03  //控制旋转的舵机的

void SetDuty(unsigned int Servo,unsigned int duty);
void SetAngle(unsigned int Servo,unsigned int angle);
void Servo0_Init(void);//底座舵机的初始化配置
void Servo12_Init(void);//两侧舵机的初始化配置
void Servo3_Init(void);//旋转角度舵机初始化
void Servo12SetAngle(unsigned int angle);


#endif


















// #define SERVO_PERIOD_US 800000       // 周期固定 20 ms → 50 Hz
// #define SERVO_MIN_US     20000        // 0°  → 0.5 ms
// #define SERVO_MAX_US    100000        // 180°→ 2.5 ms

// #define PWM_PIN_MODE               1//底部舵机的
// #define PWM0_CHANNEL                0//底部舵机的
// #define PWM0_GROUP_ID               0//底部舵机的

// // #define TEST_MAX_TIMES             5
// // #define DALAY_MS                   100
// // #define TEST_TCXO_DELAY_1000MS     1000

// // 底部舵机的pwm配置结构体,初始为90度
// extern pwm_config_t Servo0_pwm ;

// //底部舵机的初始化
// void Servo0_Init(void);
// //两侧舵机的初始化
// // void Servo12_Init();

// //任意角度设置
// errcode_t ServoSetAngle(uint8_t channel, unsigned int angle);

// errcode_t EngineTurnMid(uint8_t channel);

// errcode_t EngineTurnRight(uint8_t channel);

// errcode_t EngineTurnLeft(uint8_t channel);

// #endif

