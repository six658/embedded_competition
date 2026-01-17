#ifndef PID_CONTROL_H
#define PID_CONTROL_H
#define PID_STACK_SIZE 0x2000
#define PID_TASK_PRIO  28
typedef struct {
    // PID 参数
    float Kp;
    float Ki;
    float Kd;

    // PID 状态值（用于计算）
    float target;         // 目标值
    float current;        //当前值
    float error;            // 当前误差
    float pre_error;       // 前一次误差
    float pre_pre_error;  // 前前一次误差（增量式用）
    float integral;         // 积分项
    float output;           // 当前输出值

    // 输出限幅
    float output_min;
    float output_max;
}PIDControl;

extern PIDControl pid ;

void Pid_SetAngle(float angle);
static void pid_task(void *arg);
void pid_task_entry(void);
#endif
