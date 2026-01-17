#ifndef SERVO_CONTROL_H
#define SERVO_CONTROL_H

#include <stdint.h>

// 舵机控制接口
void Servo_Init(void);
void SetServoAngle(uint8_t angle);
void StartFeedCycle(uint8_t cycles);

// 全局状态声明
extern volatile uint8_t g_servoAngle;
extern volatile uint8_t g_feedCycles;
extern volatile uint8_t g_isFeeding;

// 云平台接口
void CloudControlServo(char *payload);
void ReportServoStatus(const char *status);

// 硬件配置
#define SERVO_PWM_GPIO IOT_IO_NAME_GPIO_2
#define SERVO_PWM_FUNC IOT_IO_FUNC_GPIO_2_GPIO

#endif
