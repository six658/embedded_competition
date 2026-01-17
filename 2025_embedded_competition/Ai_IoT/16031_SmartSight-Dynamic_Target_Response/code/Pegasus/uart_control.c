// /*
//  * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
//  * Licensed under the Apache License, Version 2.0 (the "License");
//  * you may not use this file except in compliance with the License.
//  * You may obtain a copy of the License at
//  *
//  *     http://www.apache.org/licenses/LICENSE-2.0
//  *
//  * Unless required by applicable law or agreed to in writing, software
//  * distributed under the License is distributed on an "AS IS" BASIS,
//  * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
//  * See the License for the specific language governing permissions and
//  * limitations under the License.
//  */

// #include <stdio.h>
// #include <unistd.h>
// #include <string.h>
// #include "lwip/netifapi.h"
// #include "iot_gpio_ex.h"
// #include "ohos_init.h"
// #include "cmsis_os2.h"
// #include "iot_gpio.h"
// #include "iot_uart.h"
// #include "hi_uart.h"
// #include "iot_watchdog.h"
// #include "iot_errno.h"
// #include "pwm_contrl.h"
// #include "uart.h"
// #include "hi_task.h"
// #include "udp_server.h"

// #define UDP_TASK_STACKSIZE  0x1000
// #define UDP_TASK_PRIOR 27
// #define UDP_TASK_NAME "UDP_demo"
// #define UDP_RECV_LEN (255)
// #define INVAILD_SOCKET          (-1)
// #define FREE_CPU_TIME_1S      (1000)
// #define RECV_DATA_FLAG_OTHER    (2)
// #define INVALID_VALUE           "202.202.202.202"
// #define NATIVE_IP_ADDRESS       "192.168.83.105" // 用户查找本地IP后需要进行修改
// #define UP "1"
// #define LEFT "2"
// #define RIGHT "3"
// #define DOWN "4"
// #define UP_E "5"
// #define DOWN_E "6"
// #define SEND_E "7"
// #define AUTO_E "8"
// #define AUTO_DIS "9"
// #define STOP_E "0"

// #define STOP "0"
// #define DEVICE_MSG_OK "OK"
// #define DEVICE_MSG_ERROR "ERROR"

// #define UART_BUFF_SIZE 200
// #define U_SLEEP_TIME   100000
// #define MIDDLE_X 950
// #define TARGET_Y 550       // 目标Y坐标
// #define MIN_PULSE 600      // 最小脉宽(us)
// #define MAX_PULSE 1100     // 最大脉宽(us)
// #define KP 0.15            // 比例系数
// #define KI 0.01            // 积分系数
// #define KD 0.03            // 微分系数
// // 全局变量存储坐标
// typedef struct {
//     int x_max;
//     int x_min;
//     int y_max;
//     int y_min;
// } Coordinates;

// static Coordinates g_coords = {0};
// static osMutexId_t g_coords_mutex;  // 互斥锁保护共享数据
// static int duty_change = 900;
// static void UartTask(void)
// {
//     uint32_t len = 0;
//     unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
//     // 对UART1的一些初始化 Some initialization of UART1
//     Uart1GpioInit();
//     Uart1Config();
//     while(1){
//         memset(uartReadBuff, 0, UART_BUFF_SIZE);
//         Coordinates new_coords;
//         osMutexAcquire(g_coords_mutex, osWaitForever);
//         len = IoTUartRead(HI_UART_IDX_1, uartReadBuff, UART_BUFF_SIZE);
//         // 从UART1读取数据 Read data from UART1
//         if (sscanf(uartReadBuff, "xma:%d,xmi:%d,yma:%d,ymi:%d", 
//                       &new_coords.x_max, &new_coords.x_min, 
//                       &new_coords.y_max, &new_coords.y_min) == 4) {
//             // 解析数据 Parse data
//             g_coords = new_coords;
//             printf("New coords: x=[%d,%d], y=[%d,%d]\n", 
//                       new_coords.x_min, new_coords.x_max,
//                       new_coords.y_min, new_coords.y_max);
//         } else {
//             printf("Failed to parse data: %s\n", uartReadBuff);
//             new_coords.x_max = 0;
//             new_coords.x_min = 0;
//             new_coords.y_max = 0;
//             new_coords.y_min = 0;
//             g_coords = new_coords;
//         }
//         osMutexRelease(g_coords_mutex);
//     }
    
// }

// static void CarControlTask(void)
// {
//     int last_error = 0;
//     int error = 0;
//     int integral = 0;
//     int derivative = 0;
//     pwm_init();
//     PWM_SetDutyCycle(900);
//     Coordinates current_coords={0};
//     while (1) {
//         osMutexAcquire(g_coords_mutex, osWaitForever);
//         current_coords = g_coords;
//         int x_center = (current_coords.x_max + current_coords.x_min) / 2;
//         int y_center = (current_coords.y_max + current_coords.y_min) / 2;
//         printf("Control: x_center=%d, y_center=%d\n", x_center, y_center);
//         if(x_center == 0 && y_center == 0) {
//             PWM_SetDutyCycle(duty_change);
//         }else{
//             error = TARGET_Y - y_center;
//             integral += error;
//             derivative = error - last_error;
//             last_error = error;
//             duty_change = KP * error + KI * integral + KD * derivative;
//             duty_change = (duty_change < MIN_PULSE) ? MIN_PULSE : 
//                          (duty_change > MAX_PULSE) ? MAX_PULSE : duty_change;
//             PWM_SetDutyCycle(duty_change);      //600-1400
//         }
        
//         // for(int angle=0; angle<=180; angle=angle+1) {
//         //     uint32_t pulse = 500 + (angle * 2000 / 180);
//         //     PWM_SetDutyCycle(pulse);
//         // }
//         // for(int angle=180; angle>=0; angle=angle-1) {
//         //     uint32_t pulse = 500 + (angle * 2000 / 180);
//         //     PWM_SetDutyCycle(pulse);
//         // }
//         osMutexRelease(g_coords_mutex);
//         //memset(uartReadBuff, 0, UART_BUFF_SIZE);
//         //usleep(U_SLEEP_TIME);
//         // 控制小车转动 Control the car to turn
        
        
//         // car_head();
//         // usleep(2000000);
//         // car_stop();
//         // usleep(2000000);
//         // car_down();
//         // usleep(5000000);
//         // car_stop();
//         // usleep(1000000);
//         // car_left();
//         // usleep(5000000);
//         // car_stop();
//         // usleep(1000000);
//         // car_right();
//         // usleep(5000000);
//         // car_stop();
//         // usleep(1000000);
//     }
// }
// void *UdpTask(const char *param)
// {
//     struct sockaddr_in serAddr = {0};
//     struct sockaddr_in remoteAddr = {0};
//     static int recvDataFlag = -1;
//     char *sendData = NULL;
//     int sServer = 0;
//     char state = STOP;
//     (char*)(param);
//     sServer = UdpTransportInit(serAddr, remoteAddr);
//     pritf("udp_ok");
//     int addrLen = sizeof(remoteAddr);
//     char recvData[UDP_RECV_LEN] = {0};

//     while (1) {
//         /* 255长度 */
//         int recvLen = recvfrom(sServer, recvData, UDP_RECV_LEN, 0, (struct sockaddr*)&remoteAddr, (socklen_t*)&addrLen);
//         if (recvLen) {
//             if (strstr(inet_ntoa(remoteAddr.sin_addr), INVALID_VALUE) == NULL) {
//                 // printf("A connection was received:%s\r\n", inet_ntoa(remoteAddr.sin_addr));
//                 printf("Received data:%s\r\n", recvData);
//             }
//             if(strstr(recvData, AUTO_E) != NULL){
//                 recvDataFlag = AUTO_E;
//             }else if (strstr(recvData, UP) != NULL) {
//                 //printf("Control equipment information received:%s\r\n", recvData);
//                 recvDataFlag = UP;
//             } else if (strstr(recvData, LEFT) != NULL) {
//                 //printf("Control equipment information received:%s\r\n", recvData);
//                 recvDataFlag = LEFT;
//             } else if (strstr(recvData, RIGHT) != NULL) {
//                 recvDataFlag = RIGHT;
//             } else if (strstr(recvData, DOWN) != NULL) {
//                 recvDataFlag = DOWN;
//             }else{
//                 recvDataFlag == HI_FALSE;
//             }
//         }
//         if (recvDataFlag != HI_FALSE) {
//             sendData = DEVICE_MSG_OK;
//             sendto(sServer, sendData, strlen(sendData), 0, (struct sockaddr*)&remoteAddr, addrLen);
//         } 
//         if(recvDataFlag == UP) {
//             car_head();
//         }else if(recvDataFlag == LEFT) {
//             car_left();
//         }else if(recvDataFlag == RIGHT) {
//             car_right();
//         }else if(recvDataFlag == DOWN) {
//             car_down();
//         }else if(recvDataFlag == UP_E){
//             duty_change = duty_change + 5;
//             duty_change = (duty_change < MIN_PULSE) ? MIN_PULSE : 
//                          (duty_change > MAX_PULSE) ? MAX_PULSE : duty_change;
//             PWM_SetDutyCycle(duty_change);
//         }else if(recvDataFlag == DOWN_E){
//             duty_change = duty_change + 5;
//             duty_change = (duty_change < MIN_PULSE) ? MIN_PULSE : 
//                          (duty_change > MAX_PULSE) ? MAX_PULSE : duty_change;
//             PWM_SetDutyCycle(duty_change);
//         }else if(recvDataFlag == SEND_E){
//             Send_Gun();
//         }else if(recvDataFlag == AUTO_E){
            
//         }else if(recvDataFlag == AUTO_DIS){

//         }else if(recvDataFlag == STOP_E){
//             car_stop();
//         }
//     }
//     close(sServer);
//     return NULL;
// }
// void CarEntry(void)
// {   
//     //初始化互斥锁
//     osMutexAttr_t mutex_attr = {
//         .name = "CoordsMutex",
//         .attr_bits = osMutexPrioInherit  // 优先级继承防止死锁
//     };
//     g_coords_mutex = osMutexNew(&mutex_attr);
//     if (g_coords_mutex == NULL) {
//         printf("Failed to create mutex!\n");
//         return;
//     }
//     osThreadAttr_t car_attr = {
//         .name = "CarControlTask",
//         .stack_size = 4 * 1024,  // 可根据需求调整栈大小
//         .priority = osPriorityNormal,  // 优先级略高于串口线程
//     };
//     osThreadAttr_t uart_attr = {
//         .name = "UartTask",
//         .stack_size = 4 * 1024,  // 可根据需求调整栈大小
//         .priority = osPriorityAboveNormal,  // 优先级略高于串口线程
//     };
//     IoTWatchDogDisable();
//     WifiStaModule();
//     osThreadAttr_t udp_attr = {
//         .name = "UdpTask",
//         .stack_size = UDP_TASK_STACKSIZE,
//         .priority = UDP_TASK_PRIOR,
//     };
//     if (osThreadNew((osThreadFunc_t)UdpTask, NULL, &udp_attr) == NULL) {
//         printf("[UDP] Falied to create udp!\n");
//     }
//     if (osThreadNew((osThreadFunc_t)UartTask, NULL, &car_attr) == NULL) {
//         printf("[CarControlTask] Failed to create UartTask!\n");
//     }
//     if (osThreadNew((osThreadFunc_t)CarControlTask, NULL, &car_attr) == NULL) {
//         printf("[CarControlTask] Failed to create CarControlTask!\n");
//     }
// }

// APP_FEATURE_INIT(CarEntry);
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
#include <unistd.h>
#include <string.h>
#include "lwip/netifapi.h"
#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include "pwm_contrl.h"
#include "uart.h"
#include "hi_task.h"
#include "udp_server.h"

#define UDP_TASK_STACKSIZE  0x1000
#define UDP_TASK_PRIOR 27
#define UDP_TASK_NAME "UDP_demo"
#define UDP_RECV_LEN (255)
#define INVAILD_SOCKET          (-1)
#define FREE_CPU_TIME_1S      (1000)
#define RECV_DATA_FLAG_OTHER    (2)
#define INVALID_VALUE           "202.202.202.202"
#define UP "1"
#define LEFT "2"
#define RIGHT "3"
#define DOWN "4"
#define UP_E "5"
#define DOWN_E "6"
#define SEND_E "7"
#define AUTO_E "8"
#define AUTO_DIS "9"
#define STOP_E "0"

#define STOP "0"
#define DEVICE_MSG_OK "OK"
#define DEVICE_MSG_ERROR "ERROR"

#define UART_BUFF_SIZE 200
#define U_SLEEP_TIME   100000
#define MIDDLE_X 950
#define TARGET_Y 550       // 目标Y坐标
#define MIN_PULSE 600      // 最小脉宽(us)
#define MAX_PULSE 1100     // 最大脉宽(us)
#define KP 0.15            // 比例系数
#define KI 0.01            // 积分系数
#define KD 0.03            // 微分系数
#define MAX_AREA 40000   // 最大接近面积阈值  
#define CENTER_THRESHOLD_BIG 300  // 中心位置允许误差(像素)
#define CENTER_THRESHOLD_SMALL 100
// 全局变量存储坐标
typedef struct {
    int x_max;
    int x_min;
    int y_max;
    int y_min;
} Coordinates;

// 自动模式标志
static volatile bool g_autoModeEnabled = false;
static Coordinates g_coords = {0};
static osMutexId_t g_coords_mutex;  // 互斥锁保护共享数据
static osMutexId_t g_pwm_mutex;     // PWM控制锁
static osThreadId_t g_uartTaskId = NULL;
static osThreadId_t g_carControlTaskId = NULL;
static int duty_change = 900;
static int target_locked = false;   // 目标锁定状态
static int times = 0;
static int phase = 0;
// 检查目标是否居中
bool IsTargetCentered(Coordinates coords,int CENTER_THRESHOLD) {
    int x_center = (coords.x_max + coords.x_min) / 2;
    int y_center = (coords.y_max + coords.y_min) / 2;
    
    return (abs(x_center - MIDDLE_X) < CENTER_THRESHOLD) && 
           (abs(y_center - TARGET_Y) < CENTER_THRESHOLD);
}
static void UartTask(void)
{
    uint32_t len = 0;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    
    // 对UART1的一些初始化
    Uart1GpioInit();
    Uart1Config();
    
    while(1) {
        memset(uartReadBuff, 0, UART_BUFF_SIZE);
        Coordinates new_coords;
        osMutexAcquire(g_coords_mutex, osWaitForever);
        
        len = IoTUartRead(HI_UART_IDX_1, uartReadBuff, UART_BUFF_SIZE);
        // 从UART1读取数据
        if (sscanf(uartReadBuff, "xma:%d,xmi:%d,yma:%d,ymi:%d", 
                      &new_coords.x_max, &new_coords.x_min, 
                      &new_coords.y_max, &new_coords.y_min) == 4) {
            // 解析数据
            g_coords = new_coords;
            printf("New coords: x=[%d,%d], y=[%d,%d]\n", 
                      new_coords.x_min, new_coords.x_max,
                      new_coords.y_min, new_coords.y_max);
        } else {
            printf("Failed to parse data: %s\n", uartReadBuff);
            new_coords.x_max = 0;
            new_coords.x_min = 0;
            new_coords.y_max = 0;
            new_coords.y_min = 0;
            g_coords = new_coords;
        }
        
        osMutexRelease(g_coords_mutex);
        // 短延时避免CPU占用过高
        osDelay(10); 
    }
}

static void CarControlTask(void)
{
    int last_error = 0;
    int error = 0;
    int integral = 0;
    int derivative = 0;
    Coordinates current_coords = {0};
    
    while (1) {
        // 仅在自动模式下进行控制
        if (g_autoModeEnabled) {
            osMutexAcquire(g_coords_mutex, osWaitForever);
            current_coords = g_coords;
            int x_center = (current_coords.x_max + current_coords.x_min) / 2;
            int y_center = (current_coords.y_max + current_coords.y_min) / 2;
            int area = (current_coords.x_max - current_coords.x_min) * 
                      (current_coords.y_max - current_coords.y_min);
            printf("Control: x_center=%d, y_center=%d\n", x_center, y_center);
            
            if(x_center == 0 && y_center == 0) {
                PWM_SetDutyCycle(duty_change);
                if(times < 4) {
                    times++;
                } 
                if(phase == 1){
                    car_stop();
                    times = 0;
                }else if(phase == 3){
                    car_stop();
                    times = 0;
                }else if(phase == 2&&times == 4){
                    car_stop();
                    times = 0;
                }
                printf("Target lost!\n");
                target_locked = false;
                
            } else {
                if(!IsTargetCentered(current_coords, CENTER_THRESHOLD_BIG)){
                    // 阶段1：调整位置
                    error = TARGET_Y - y_center;
                    integral += error;
                    derivative = error - last_error;
                    last_error = error;
                
                    // PID计算
                    duty_change = 900 + (KP * error + KI * integral + KD * derivative);
                    duty_change = (duty_change < MIN_PULSE) ? MIN_PULSE : 
                                (duty_change > MAX_PULSE) ? MAX_PULSE : duty_change;
                    PWM_SetDutyCycle(duty_change);
                    TrackMiddleX(x_center, MIDDLE_X);
                    printf("Adjusting position...\n");
                    target_locked = false;
                    phase = 1;
                }
                else if(area < MAX_AREA) {
                    // 阶段2：接近目标
                    car_head(); 
                    printf("Approaching target...\n");
                    target_locked = false;
                    phase = 2;
                }
                else if(!IsTargetCentered(current_coords, CENTER_THRESHOLD_SMALL)){
                    // 阶段1：调整位置
                    error = TARGET_Y - y_center;
                    integral += error;
                    derivative = error - last_error;
                    last_error = error;
                
                    // PID计算
                    duty_change = 900 + (KP * error + KI * integral + KD * derivative);
                    duty_change = (duty_change < MIN_PULSE) ? MIN_PULSE : 
                                (duty_change > MAX_PULSE) ? MAX_PULSE : duty_change;
                    PWM_SetDutyCycle(duty_change);
                    TrackMiddleX(x_center, MIDDLE_X);
                    printf("Adjusting position...\n");
                    target_locked = false;
                    phase = 3;
                }
                else {
                    // 阶段3：目标锁定
                    car_stop();
                    if(!target_locked) {
                        printf("Target locked!\n");
                        // target_locked = true;
                        SafeSendGun();
                    }
                }
            // if (current_coords.x_max > 0 && current_coords.x_min > 0) {
            //     TrackMiddleX(x_center, MIDDLE_X);
            // } else {
            //     car_stop();
            // }
            }
            osMutexRelease(g_coords_mutex);
            // 无论是否在自动模式，都进行短暂延时
            osDelay(20);
        }
    }
}
static osMutexId_t g_pwm_mutex;
void *UdpTask(const char *param)
{
    struct sockaddr_in serAddr = {0};
    struct sockaddr_in remoteAddr = {0};
    static int recvDataFlag = -1;
    char *sendData = NULL;
    int sServer = 0;
    char state = STOP;
    
    (char*)(param);
    
    sServer = UdpTransportInit(serAddr, remoteAddr);
    printf("udp_ok\n");  // 修正打印函数名
    int addrLen = sizeof(remoteAddr);
    char recvData[UDP_RECV_LEN] = {0};
    pwm_init();
    PWM_SetDutyCycle(900);
    while (1) {
        /* 255长度 */
        int recvLen = recvfrom(sServer, recvData, UDP_RECV_LEN, 0, (struct sockaddr*)&remoteAddr, (socklen_t*)&addrLen);
        if (recvLen > 0) {
            if (strstr(inet_ntoa(remoteAddr.sin_addr), INVALID_VALUE) == NULL) {
                printf("Received data:%s\r\n", recvData);
            }
            
            if(strstr(recvData, AUTO_E) != NULL) {
                // 启用自动模式
                if (!g_autoModeEnabled) {
                    printf("Enabling auto mode...\n");
                    
                    // 创建UART任务
                    osThreadAttr_t uart_attr = {
                        .name = "UartTask",
                        .stack_size = 4 * 1024,
                        .priority = osPriorityAboveNormal,
                    };
                    g_uartTaskId = osThreadNew((osThreadFunc_t)UartTask, NULL, &uart_attr);
                    if (g_uartTaskId == NULL) {
                        printf("[UartTask] Failed to create UartTask!\n");
                    }
                    
                    // 创建CarControl任务
                    osThreadAttr_t car_attr = {
                        .name = "CarControlTask",
                        .stack_size = 4 * 1024,
                        .priority = osPriorityNormal,
                    };
                    g_carControlTaskId = osThreadNew((osThreadFunc_t)CarControlTask, NULL, &car_attr);
                    if (g_carControlTaskId == NULL) {
                        printf("[CarControlTask] Failed to create CarControlTask!\n");
                    }
                    
                    g_autoModeEnabled = true;
                }
                recvDataFlag = AUTO_E;
            } else if (strstr(recvData, AUTO_DIS) != NULL) {
                // 禁用自动模式
                if (g_autoModeEnabled) {
                    printf("Disabling auto mode...\n");
                    g_autoModeEnabled = false;
                    
                    // 停止任务 (安全地终止线程的更好方法可能需要实现)
                    if (g_uartTaskId != NULL) {
                        osThreadTerminate(g_uartTaskId);
                        g_uartTaskId = NULL;
                    }
                    
                    if (g_carControlTaskId != NULL) {
                        osThreadTerminate(g_carControlTaskId);
                        g_carControlTaskId = NULL;
                    }
                    
                    // 停止PWM输出
                    car_stop();
                }
                recvDataFlag = AUTO_DIS;
            } else if (strstr(recvData, UP) != NULL) {
                recvDataFlag = UP;
            } else if (strstr(recvData, LEFT) != NULL) {
                recvDataFlag = LEFT;
            } else if (strstr(recvData, RIGHT) != NULL) {
                recvDataFlag = RIGHT;
            } else if (strstr(recvData, DOWN) != NULL) {
                recvDataFlag = DOWN;
            } else if (strstr(recvData, UP_E) != NULL) {
                recvDataFlag = UP_E;
            } else if (strstr(recvData, DOWN_E) != NULL) {
                recvDataFlag = DOWN_E;
            } else if (strstr(recvData, SEND_E) != NULL) {
                recvDataFlag = SEND_E;
            } else if (strstr(recvData, STOP_E) != NULL) {
                recvDataFlag = STOP_E;
            } else {
                recvDataFlag = HI_FALSE;
            }
        }
        
        // 仅在非自动模式下处理手动控制命令
        if (!g_autoModeEnabled && recvDataFlag != HI_FALSE) {
            sendData = DEVICE_MSG_OK;
            sendto(sServer, sendData, strlen(sendData), 0, (struct sockaddr*)&remoteAddr, addrLen);
            
            if(recvDataFlag == UP) {
                car_head();
            } else if(recvDataFlag == LEFT) {
                car_left();
            } else if(recvDataFlag == RIGHT) {
                car_right();
            } else if(recvDataFlag == DOWN) {
                car_down();
            } else if (recvDataFlag == UP_E) {
                duty_change = duty_change + 20;
                duty_change = (duty_change < MIN_PULSE) ? MIN_PULSE : 
                             (duty_change > MAX_PULSE) ? MAX_PULSE : duty_change;
                osMutexAcquire(g_coords_mutex, osWaitForever);
                PWM_SetDutyCycle(duty_change);
                // for(int angle=0; angle<=180; angle=angle+1) {
                //     uint32_t pulse = 500 + (angle * 2000 / 180);
                //         PWM_SetDutyCycle(pulse);
                //     }
                // for(int angle=180; angle>=0; angle=angle-1) {
                //     uint32_t pulse = 500 + (angle * 2000 / 180);
                //     PWM_SetDutyCycle(pulse);
                //     }
                osMutexRelease(g_coords_mutex);
            } else if (recvDataFlag == DOWN_E) {
                duty_change = duty_change - 20;
                duty_change = (duty_change < MIN_PULSE) ? MIN_PULSE : 
                             (duty_change > MAX_PULSE) ? MAX_PULSE : duty_change;
                osMutexAcquire(g_coords_mutex, osWaitForever);
                
                PWM_SetDutyCycle(duty_change);
                osMutexRelease(g_coords_mutex);
            } else if (recvDataFlag == SEND_E) {
                Send_Gun();
            } else if(recvDataFlag == STOP_E){
                car_stop();
            }
        }
    }
    
    close(sServer);
    return NULL;
}

void CarEntry(void)
{   
    // 初始化互斥锁
    osMutexAttr_t mutex_attr = {
        .name = "CoordsMutex",
        .attr_bits = osMutexPrioInherit  // 优先级继承防止死锁
    };
    g_coords_mutex = osMutexNew(&mutex_attr);
    osMutexAttr_t pwm_attr = {
        .name = "PwmMutex", 
        .attr_bits = osMutexPrioInherit};
    g_pwm_mutex = osMutexNew(&pwm_attr);
    if (g_coords_mutex == NULL) {
        printf("Failed to create mutex!\n");
        return;
    }
    IoTWatchDogDisable();
    WifiStaModule();
    
    // 只创建UDP任务，UART和CarControl任务将在收到AUTO_E信号后创建
    osThreadAttr_t udp_attr = {
        .name = "UdpTask",
        .stack_size = UDP_TASK_STACKSIZE,
        .priority = UDP_TASK_PRIOR,
    };
    
    if (osThreadNew((osThreadFunc_t)UdpTask, NULL, &udp_attr) == NULL) {
        printf("[UDP] Failed to create udp task!\n");
    }
    
    printf("System initialized. Waiting for AUTO_E command to enable auto mode...\n");
}

SYS_RUN(CarEntry);