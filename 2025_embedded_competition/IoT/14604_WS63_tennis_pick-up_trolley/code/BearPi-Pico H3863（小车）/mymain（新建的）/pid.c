#include "pid.h"

void PID_Init(PID_t *pid, float kp, float ki, float kd, float max_output) {
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
    pid->integral = 0;
    pid->last_error = 0;
    pid->setpoint = 0;
    pid->max_output = max_output;
    pid->max_integral = max_output * 2; // 经验值，可调整
}

float PID_Compute(PID_t *pid, float measured, float dt) {
    // 计算误差
    float error = pid->setpoint - measured;

    // 计算比例项
    float proportional = pid->kp * error;

    // 计算积分项(带限幅)
    pid->integral += error * dt;
    if (pid->integral > pid->max_integral) pid->integral = pid->max_integral;
    if (pid->integral < -pid->max_integral) pid->integral = -pid->max_integral;
    float integral = pid->ki * pid->integral;

    // 计算微分项
    float derivative = (dt > 0) ? (pid->kd * (error - pid->last_error) / dt) : 0;

    // 更新上一次误差
    pid->last_error = error;

    // 计算总输出
    float output = proportional + integral + derivative;

    // 输出限幅
    if (output > pid->max_output) output = pid->max_output;
    if (output < -pid->max_output) output = -pid->max_output;

    return output;
}

void PID_Reset(PID_t *pid) {
    pid->integral = 0;
    pid->last_error = 0;
}

void PID_SetOutputLimits(PID_t *pid, float max_output) {
    pid->max_output = max_output;
}
