#include "pinctrl.h"
#include "gpio.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "tcxo.h"
#ifndef PID_H
#define PID_H
typedef struct {
    float kp;           // 比例系数
    float ki;           // 积分系数
    float kd;           // 微分系数
    float integral;     // 积分项
    float last_error;   // 上一次误差
    float setpoint;     // 目标值
    float max_output;   // 最大输出限制(新增)
    float max_integral; // 积分限幅(新增)
} PID_t;

void PID_Init(PID_t *pid, float kp, float ki, float kd, float max_output);

float PID_Compute(PID_t *pid, float measured, float dt);

void PID_Reset(PID_t *pid);

void PID_SetOutputLimits(PID_t *pid, float max_output);

#endif // PID_H