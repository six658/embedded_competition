/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_io.h"
#include "iot_gpio_ex.h"
#include "iot_watchdog.h"
#include "hi_time.h"
#include "iot_pwm.h"

#define IOT_PWM_PORT_PWM0   0  // PWM通道0
#define IOT_PWM_BEEP        9  // 蜂鸣器连接的GPIO引脚
#define IOT_UART_IDX_2  (2)
#define STACK_SIZE   (1024 * 4)
#define DELAY_US     (100000)
#define COUNT 10
#define FREQ_TIME 20000
#define MIN_PULSE 500    // 0度对应脉冲宽度
#define MAX_PULSE 2500   // 180度对应脉冲宽度
#define STEP_ANGLE 5     // 每次转动5度

// PID控制器结构
typedef struct {
    double kp;           // 比例系数
    double ki;           // 积分系数
    double kd;           // 微分系数
    double integral;     // 积分累计值
    double prev_error;   // 上次误差
} PIDController;

// 舵机索引
typedef enum {
    SERVO_1,
    SERVO_2,
    SERVO_COUNT
} ServoIndex;

// 舵机状态结构
typedef struct {
    ServoIndex index;    // 舵机索引
    int gpio_pin;        // 舵机控制引脚
    double current_angle;// 当前角度
    double target_angle;  // 目标角度
    PIDController pid;    // PID控制器
    osMessageQueueId_t cmd_queue; // 指令队列
} ServoState;

// 舵机指令类型
typedef struct {
    int cmd;    // 0:不动, 1:左转, 2:右转
} ServoCmd;

// 全局舵机状态数组
static ServoState servo_states[SERVO_COUNT];
static osMessageQueueId_t uart_queue;

// PID控制器初始化
void PID_Init(PIDController *pid, double kp, double ki, double kd) {
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
    pid->integral = 0.0;
    pid->prev_error = 0.0;
}

// PID计算函数
double PID_Compute(PIDController *pid, double setpoint, double actual) {
    double error = setpoint - actual;
    
    // 比例项
    double proportional = pid->kp * error;
    
    // 积分项
    pid->integral += error;
    double integral = pid->ki * pid->integral;
    
    // 微分项
    double derivative = pid->kd * (error - pid->prev_error);
    pid->prev_error = error;
    
    return proportional + integral + derivative;
}

// 根据角度计算脉冲宽度
unsigned int AngleToPulse(double angle) {
    if (angle > 180.0) angle = 180.0;
    if (angle < 0.0) angle = 0.0;
    return (unsigned int)(MIN_PULSE + (angle * (MAX_PULSE - MIN_PULSE)) / 180.0);
}

// 使用PID控制设置舵机角度
void SetEngineAngleWithPID(ServoState *state) {
    // 计算PID输出
    double pid_output = PID_Compute(&state->pid, state->target_angle, state->current_angle);
    
    // 应用PID输出调整角度
    double adjusted_angle = state->current_angle + pid_output;
    
    // 确保角度在合理范围内
    if (adjusted_angle > 180.0) adjusted_angle = 180.0;
    if (adjusted_angle < 0.0) adjusted_angle = 0.0;
    
    // 转换为脉冲宽度
    unsigned int pulse = AngleToPulse(adjusted_angle);
    
    // 生成PWM信号
    for (int i = 0; i < COUNT; i++) {
        IoTGpioSetOutputVal(state->gpio_pin, IOT_GPIO_VALUE1);
        hi_udelay(pulse);
        IoTGpioSetOutputVal(state->gpio_pin, IOT_GPIO_VALUE0);
        hi_udelay(FREQ_TIME - pulse);
    }
    
    // 更新当前角度（理想情况下应有实际反馈）
    state->current_angle = adjusted_angle;
}

// 初始化串口
int usr_uart_config(void) {
    IotUartAttribute g_uart_cfg = {115200, 8, 1, IOT_UART_PARITY_NONE, 500, 500, 0};
    int ret = IoTUartInit(IOT_UART_IDX_2, &g_uart_cfg);
    if (ret != 0) {
        printf("uart init fail\r\n");
    }
    return ret;
}

static void *PWMBeepTask(const char *arg) {
    (void)arg;
    IoTPwmStart(IOT_PWM_PORT_PWM0, 50, 4000);
    while (1) {
        osDelay(osWaitForever);
    }
}

static void InitBeeper(void) {
    IoTGpioInit(IOT_PWM_BEEP);
    IoSetFunc(IOT_PWM_BEEP, 5);
    IoTGpioSetDir(IOT_PWM_BEEP, IOT_GPIO_DIR_OUT);
    IoTPwmInit(IOT_PWM_PORT_PWM0);
}

static void UartTask(void *arg) {
    (void)arg;
    unsigned char uartReadBuff[2048] = {0};
    printf("[UartTask] started\n");
    usr_uart_config();
    
    while (1) {
        unsigned int len = IoTUartRead(IOT_UART_IDX_2, uartReadBuff, sizeof(uartReadBuff)-1);
        if (len > 0) {
            uartReadBuff[len] = '\0';
            printf("[UartTask] received: %s\r\n", uartReadBuff);
            if (uart_queue != NULL) {
                osMessageQueuePut(uart_queue, uartReadBuff, 0, 0);
            }
        }
        usleep(DELAY_US);
    }
}

static void CommandDispatchTask(void *arg) {
    (void)arg;
    printf("[CommandDispatchTask] started\n");
    char buffer[32];
    
    while (1) {
        if (osMessageQueueGet(uart_queue, buffer, NULL, osWaitForever) == osOK) {
            if (strlen(buffer) < 3) continue;
            
            char cmd1_str[3] = {buffer[0], '\0'};
            char cmd2_str[3] = {buffer[2], '\0'};
            int cmd1 = atoi(cmd1_str);
            int cmd2 = atoi(cmd2_str);
            
            if (cmd1 < 0 || cmd1 > 2) cmd1 = 0;
            if (cmd2 < 0 || cmd2 > 2) cmd2 = 0;
            
            printf("[CommandDispatchTask] servo1=%d, servo2=%d\n", cmd1, cmd2);
            
            // 更新目标角度
            if (cmd1 != 0) {
                if (cmd1 == 1) {
                    servo_states[SERVO_1].target_angle = 
                        (servo_states[SERVO_1].target_angle - STEP_ANGLE < 0) ? 
                        0 : servo_states[SERVO_1].target_angle - STEP_ANGLE;
                } else if (cmd1 == 2) {
                    servo_states[SERVO_1].target_angle = 
                        (servo_states[SERVO_1].target_angle + STEP_ANGLE > 180) ? 
                        180 : servo_states[SERVO_1].target_angle + STEP_ANGLE;
                }
                printf("Servo1 target angle set to: %.1f°\n", servo_states[SERVO_1].target_angle);
            }
            
            if (cmd2 != 0) {
                if (cmd2 == 1) {
                    servo_states[SERVO_2].target_angle = 
                        (servo_states[SERVO_2].target_angle - STEP_ANGLE < 0) ? 
                        0 : servo_states[SERVO_2].target_angle - STEP_ANGLE;
                } else if (cmd2 == 2) {
                    servo_states[SERVO_2].target_angle = 
                        (servo_states[SERVO_2].target_angle + STEP_ANGLE > 180) ? 
                        180 : servo_states[SERVO_2].target_angle + STEP_ANGLE;
                }
                printf("Servo2 target angle set to: %.1f°\n", servo_states[SERVO_2].target_angle);
            }
        }
    }
}

// 舵机任务函数（PID控制循环）
void ServoTask(void *arg) {
    ServoState *state = (ServoState *)arg;
    printf("[ServoTask %d] started\n", state->index + 1);
    
    // 初始化舵机GPIO
    IoTGpioInit(state->gpio_pin);
    IoSetFunc(state->gpio_pin, 
              (state->index == SERVO_1) ? IOT_IO_FUNC_GPIO_2_GPIO : IOT_IO_FUNC_GPIO_3_GPIO);
    IoTGpioSetDir(state->gpio_pin, IOT_GPIO_DIR_OUT);
    
    // 初始化舵机位置
    state->current_angle = 90.0;
    state->target_angle = 90.0;
    
    while (1) {
        // 持续使用PID控制保持位置
        SetEngineAngleWithPID(state);
        osDelay(20); // 控制周期约20ms
    }
}

void Sg92rSampleEntry(void) {
    osThreadAttr_t attr;
    IoTWatchDogDisable();
    
    uart_queue = osMessageQueueNew(5, sizeof(char[32]), NULL);
    
    // 初始化舵机状态（带PID控制器）
    servo_states[SERVO_1] = (ServoState){
        SERVO_1, 
        IOT_IO_NAME_GPIO_2, 
        90.0, 
        90.0,
        {0}, // PID结构将单独初始化
        osMessageQueueNew(5, sizeof(ServoCmd), NULL)
    };
    PID_Init(&servo_states[SERVO_1].pid, 1.5, 0.1, 0.2); // Kp=1.5, Ki=0.1, Kd=0.2
    
    servo_states[SERVO_2] = (ServoState){
        SERVO_2, 
        IOT_IO_NAME_GPIO_3, 
        90.0, 
        90.0,
        {0},
        osMessageQueueNew(5, sizeof(ServoCmd), NULL)
    };
    PID_Init(&servo_states[SERVO_2].pid, 1.5, 0.1, 0.2);
    
    // 创建串口任务
    attr = (osThreadAttr_t){
        .name = "UartTask",
        .stack_size = STACK_SIZE,
        .priority = osPriorityNormal,
    };
    osThreadNew(UartTask, NULL, &attr);
    
    // 创建指令分发任务
    attr.name = "CommandDispatchTask";
    osThreadNew(CommandDispatchTask, NULL, &attr);
    
    // 创建舵机任务
    attr.name = "Servo1Task";
    attr.priority = osPriorityAboveNormal;
    osThreadNew(ServoTask, &servo_states[SERVO_1], &attr);
    
    attr.name = "Servo2Task";
    osThreadNew(ServoTask, &servo_states[SERVO_2], &attr);
    
    // 初始化蜂鸣器
    InitBeeper();
    attr.name = "PWMBeepTask";
    attr.stack_size = 1024;
    osThreadNew((osThreadFunc_t)PWMBeepTask, NULL, &attr);
}

APP_FEATURE_INIT(Sg92rSampleEntry);