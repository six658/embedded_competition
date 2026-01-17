/*
 * @Author: 
 * @Date: 2025-05-04 19:31:55
 * @brief: 跌倒检测任务
 * @LastEditTime: 2025-07-10 09:54:07
 * @FilePath: \hi3861\src\vendor\smart_glasses_project\smart_glasses\application\Falldetect_Task.c
 */

 #include "Falldetect_Task.h"

//任务栈大小
#define TASK_STACK_SIZE 1024
//任务函数声明
osThreadId_t IMU_Task_ID = 0; 

#include <stdio.h>
#include <math.h>
#include "hi_gpio.h"

typedef struct {
    float x;  // 陀螺仪X轴数据(角速度)
    float y;  // 陀螺仪Y轴数据
    float z;  // 陀螺仪Z轴数据
} atk_ms901m_gyro_data_t;

typedef struct {
    float x;  // 加速度计X轴数据
    float y;  // 加速度计Y轴数据
    float z;  // 加速度计Z轴数据
} atk_ms901m_accelerometer_data_t;

typedef enum {
    FALL_STATE_NORMAL = 0,    // 正常状态
    FALL_STATE_DETECTING,     // 检测到可能摔跤
    FALL_STATE_FALLEN         // 确认摔跤
} FallDetectionState;

static FallDetectionState fall_state = FALL_STATE_NORMAL;
static uint32_t fall_detection_count = 0;
static const uint32_t FALL_CONFIRM_THRESHOLD = 5;  // 连续检测次数阈值
static const float ACCELERATION_THRESHOLD = 1.5;   // 加速度阈值(g)
static const float ANGLE_THRESHOLD = 150.0;        // 角度阈值(度)

/**
 *  
 *  
 */
void IMU_Task(void) {
    uart0_init(115200);
    
    atk_ms901m_gyro_data_t gyro_data;
    atk_ms901m_accelerometer_data_t accel_data;
    
    while (1) {
        uint8_t result = atk_ms901m_get_gyro_accelerometer(&gyro_data, &accel_data, 100);
        
        if (result == 0) { 
            float acceleration = sqrtf(
                accel_data.x * accel_data.x + 
                accel_data.y * accel_data.y + 
                accel_data.z * accel_data.z
            );
            
            float roll = gyro_data.x;   
            float pitch = gyro_data.y;  
            
            float angle_sum = fabs(roll) + fabs(pitch);
            
            if (angle_sum > ANGLE_THRESHOLD && acceleration > ACCELERATION_THRESHOLD) {
                fall_detection_count++;
                
                if (fall_detection_count >= FALL_CONFIRM_THRESHOLD) {
                    fall_state = FALL_STATE_FALLEN;
                } else {
                    fall_state = FALL_STATE_DETECTING;
                }
            } else {
                // 恢复正常状态
                fall_detection_count = 0;
                fall_state = FALL_STATE_NORMAL;
            }
        }
        delay_ms(20);
    }
}

/**
 * @description: 启动摔跤检测任务
 * @param 
 * @brief 
 * @return 
 */
void IMU_Task_run(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "IMU_Task";              // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = TASK_STACK_SIZE;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级:wq

    IMU_Task_ID = osThreadNew((osThreadFunc_t)IMU_Task, NULL, &taskOptions); // 创建任务1
    if (IMU_Task_ID != NULL) 
    {
        printf("ID = %d, Create IMU_Task is OK!\r\n", IMU_Task);
    }
}