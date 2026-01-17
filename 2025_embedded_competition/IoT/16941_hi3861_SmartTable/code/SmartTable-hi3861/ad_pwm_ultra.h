//本文件负责超声波测距，光照强度的ad采集和pwm调光
#ifndef _AD_PWM_ULTRA_H
#define _AD_PWM_ULTRA_H
 // 宏定义
 #define IOT_PWM_PORT_PWM2   2
 #define IOT_PWM_PORT_PWM0   0
 #define IOT_FREQ            65535
 #define ADC_CHANNEL         IOT_ADC_CHANNEL_0
 #define ULTRASONIC_GPIO     IOT_IO_NAME_GPIO_12 // 超声波传感器 GPIO
 #define PWM_MIN_DUTY        0
 #define PWM_MAX_DUTY        99//占空比为0-99
 #define ADC_MAX_VALUE       1000
 
 //先测试超声波，其他两个暂时没有初始化==>超声波正常

 extern volatile unsigned short adcValue; // ADC 采集值

 //超声波初始化
 void Hcsr04Init(void);
 void AdcInit(void);
void PwmInit(void);
 #define DELAY_US20    20
#define DELAY_MS10    10
extern volatile unsigned short adcValue; // ADC 采集值
extern volatile float distance;//距离采集值

//算距离的函数
 float GetDistance(void);
 #define limit 100.0 // 设置距离限制为50cm Set the distance limit to 20cm
 //超声波传感器历程
 void Hcsr04Task(void);

 #define IOT_SUCCESS    0
 // ADC 采集PWM 输出线程
 void AdcPwmTask(void);
 #endif