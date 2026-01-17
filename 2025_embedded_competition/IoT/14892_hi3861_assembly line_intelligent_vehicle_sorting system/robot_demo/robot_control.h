// robot_ctrl.h

#ifndef __APP_DEMO_ROBOT_CAR_H__
#define __APP_DEMO_ROBOT_CAR_H__


#define     CAR_CONTROL_DEMO_TASK_STAK_SIZE   (1024*10)
#define     CAR_CONTROL_DEMO_TASK_PRIORITY    (25)
#define     DISTANCE_BETWEEN_CAR_AND_OBSTACLE (20)
#define     KEY_INTERRUPT_PROTECT_TIME        (30)
#define     CAR_TURN_LEFT                     (0)
#define     CAR_TURN_RIGHT                    (1)
#define CAR_TURNING 5 // 新增一个状态，数值不与其他重复即可

typedef enum {
    CAR_WAITING_FOR_CMD = 0, // [新增] 0. 等待网络指令状态
    CAR_STOP_STATUS,         // 1. 停止状态 (原为0)
    CAR_OBSTACLE_AVOIDANCE_STATUS, 
    CAR_TRACE_STATUS,
    // [新增] 增加一个新的状态，用于等待光电门触发
    CAR_WAITING_FOR_TRIGGER,
    CAR_TURNING_180_STATUS=6 
} CarStatus;

void switch_init(void);
void interrupt_monitor(void);
#endif