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
#include <string.h>
#include "iot_config.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifi_connecter.h"
#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "iot_watchdog.h"
#include "cjson_init.h"
#include "hi_stdlib.h"
#include "app_demo_iot.h"

#include <memory.h>
#include "hi_io.h"
#include "hi_gpio.h"
#include "hi_pwm.h"
#include "hi_task.h"
#include "hi_types_base.h"
#include "hi_time.h"
#include "hcsr04.h"
#include "sg92r_control.h"
#include "motor_control.h"

#include <unistd.h>
#include "pca9555.h"
#include "iot_pwm.h"
#include "oled_ssd1306.h"
#include <stdint.h>
#include "iot_i2c.h"
#include "iot_errno.h"
#include "hi_errno.h"
#include "hi_i2c.h"
#include "gyro.h"
#include <stdbool.h>

#define YAW                 (150.0)
int id4 = 0;
// 结构体定义
#define INFO_HISTORY_MAX 64
typedef struct {
    char payload[128];           // 直接存储payload字符串
    unsigned int exec_time_ms;   // 执行时间间隔
} InfoHistory;

typedef enum {
    CMD_DIRECTION,
    CMD_ENGINE
} CmdType;

typedef struct {
    CmdType type;
    int param;               // 方向/舵机参数
    unsigned int exec_time_ms;
} InfoHistoryStruct;

// 全局历史记录数组及计数
static InfoHistoryStruct g_info_history1[INFO_HISTORY_MAX];
static int g_info_history_cnt1 = 0;
static InfoHistoryStruct g_info_history2[INFO_HISTORY_MAX];
static int g_info_history_cnt2 = 0;

// 上一次记录时间
static unsigned int last_record_time = 0;

/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
/* oc request id */
#define CN_COMMAND_INDEX                    "commands/request_id="
/* oc report HiSpark attribute */

#define CONTROL_MODE                 "mode"
#define CONTROL_MODE_SETPATH         "0"
#define CONTROL_MODE_AUTOPATH        "1"
int mode = 0;

#define CONTROL_DIRECTION             "direction"
#define CONTROL_DIRECTION_FORWARD     "forward"
#define CONTROL_DIRECTION_BACKWARD    "backward"
#define CONTROL_DIRECTION_LEFT        "left"
#define CONTROL_DIRECTION_RIGHT       "right"
#define CONTROL_DIRECTION_STOP        "stop"
int direction = 4; // 0:前进, 1:后退, 2:左转, 3:右转, 4:停止

#define CONTROL_ENGINE            "engine"
#define CONTROL_ENGINE_MIDDLE   "engine_middle"
#define CONTROL_ENGINE_LEFT     "engine_left"
#define CONTROL_ENGINE_RIGHT    "engine_right"
int engine = 0; // 0:中间, 1:左侧, 2:右侧

#define CONTROL_RECORD          "record"
#define CONTROL_RECORD_OFF      "0"
#define CONTROL_RECORD_ON_1       "1"
#define CONTROL_RECORD_ON_2       "2"
#define CONTROL_RECORD_CLEAN      "clean"
int record = 0; // 0:关闭, 1:开启1, 2:开启2, 3:清除记录

#define CONTROL_READING      "reading"
#define CONTROL_READING_OFF      "0"
#define CONTROL_READING_ON1       "1"
#define CONTROL_READING_ON2       "2"
int reading = 0; // 0:关闭, 1:复现记录1, 2:复现记录2

#define CONTROL_PROGRSS             "progress"
#define TASK_SLEEP_1000MS (1000)


#define IOT_I2C_IDX_BAUDRATE (400 * 1000)
#define CW2015_I2C_IDX 0
#define IOT_PWM_PORT_PWM3   3
#define CW2015_READ_ADDR     (0xC5)
#define CW2015_WRITE_ADDR    (0xC4)
#define WRITELEN  2
#define CW2015_HIGHT_REGISTER 0x02
#define CW2015_LOW_REGISTER   0x03
#define CW2015_WAKE_REGISTER  0x0A
#define DELYA_US20            20
#define STACK_SIZE          1024
#define GREEN_LED_GPIO      IOT_IO_NAME_GPIO_10   // 绿色LED（PWM2）
#define YELLOW_LED_GPIO     IOT_IO_NAME_GPIO_5   // 黄色LED
#define RED_LED_GPIO        IOT_IO_NAME_GPIO_9   // 红色LED
#define GREEN_PWM_PORT      IOT_PWM_PORT_PWM2
#define PWM_FREQ            65535
#define IOT_PWM_PORT_PWM2   2 
#define LED_LOOP    10
#define DELYA_MS    1000
#define DELAY_US20    20
#define DELAY_MS10    10




float g_distance = 100.0;              // 距离数据，初始设为较大值
osSemaphoreId_t g_distanceSemaphore; // 信号量句柄
osMutexId_t g_oledMutex; // 新增全局互斥锁
static int turn_flag = 0; // 全局转向标志
int id1  = 0;
int id2  = 0;
int id3  = 0;

void TrafficLightMsgRcvCallBack(char *payload);
void car_f(void);
void car_b(void);
void car_s(void);
void car_turnl(void);
void car_turnr(void);
float GetDistance(void);
void LedExampleEntry(void);
void TraColorLampControl(void);
void Hcsr04SampleTask(void);
void CW2015Task(void);
void LedControlTask(void);

void car_f() {
    // 前进
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE0);
}

void car_b() {
    // 后退
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE1);
}

void car_s() {
    // 停止
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE0);
}

void car_turnr() {
    // 右转
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE0);
}

void car_turnl() {
    // 左转
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_5, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE0);
}

uint32_t Cw20_WriteRead(uint8_t reg_high_8bit_cmd, uint8_t send_len, uint8_t read_len) {
    uint32_t status = 0;
    uint32_t ret = 0;
    uint8_t recvData[888] = {0};
    hi_i2c_data i2c_write_cmd_addr = {0};
    uint8_t send_user_cmd[1] = {reg_high_8bit_cmd};
    memset(recvData, 0x0, sizeof(recvData));
    i2c_write_cmd_addr.send_buf = send_user_cmd;
    i2c_write_cmd_addr.send_len = send_len;
    i2c_write_cmd_addr.receive_buf = recvData;
    i2c_write_cmd_addr.receive_len = read_len;
    status = hi_i2c_writeread(CW2015_I2C_IDX, CW2015_READ_ADDR, &i2c_write_cmd_addr);
    if (status != IOT_SUCCESS) {
        printf("I2cRead() failed, %0X!\n", status);
        return status;
    }
    ret = recvData[0];
    return ret;
}

uint32_t Cw20_Write(uint8_t addr, uint8_t writedata, uint32_t buffLen) {
    uint8_t buffer[2] = {addr, writedata};
    uint32_t retval = IoTI2cWrite(CW2015_I2C_IDX, CW2015_WRITE_ADDR, buffer, buffLen);
    if (retval != IOT_SUCCESS) {
        printf("IoTI2cWrite(%02X) failed, %0X!\n", buffer[0], retval);
        return retval;
    }
    printf("IoTI2cWrite(%02X)\r\n", buffer[0]);
    return IOT_SUCCESS;
}

void CW2015Init(void) {
    /* 初始化I2C设备0，并指定波特率为400k */
    IoTI2cInit(CW2015_I2C_IDX, IOT_I2C_IDX_BAUDRATE);
    /* 设置I2C设备0的波特率为400k */
    IoTI2cSetBaudrate(CW2015_I2C_IDX, IOT_I2C_IDX_BAUDRATE);
    /* 设置GPIO13的管脚复用关系为I2C0_SDA */
    IoSetFunc(IOT_IO_NAME_GPIO_13, IOT_IO_FUNC_GPIO_13_I2C0_SDA);
    /* 设置GPIO14的管脚复用关系为I2C0_SCL */
    IoSetFunc(IOT_IO_NAME_GPIO_14, IOT_IO_FUNC_GPIO_14_I2C0_SCL);
}

void LedExampleEntry(void) {
    // LED和电机GPIO初始化
    IoTGpioInit(IOT_IO_NAME_GPIO_9);
    IoTGpioInit(IOT_IO_NAME_GPIO_5);
    IoTGpioInit(IOT_IO_NAME_GPIO_6);
    IoTGpioInit(IOT_IO_NAME_GPIO_10);
    
    // 设置管脚复用为GPIO
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_GPIO);
    
    // 设置GPIO方向为输出
    IoTGpioSetDir(IOT_IO_NAME_GPIO_9, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_5, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_6, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_10, IOT_GPIO_DIR_OUT);
    
    TraColorLampControl(); // 初始化LED控制
    
    // 初始化OLED互斥锁
    g_oledMutex = osMutexNew(NULL);
    OledInit(); // 只初始化一次

    while (1) {
        float currentDistance = 50.0;
        osSemaphoreAcquire(g_distanceSemaphore, osWaitForever); // 获取信号量
        currentDistance = g_distance; // 读取距离数据
        osSemaphoreRelease(g_distanceSemaphore); // 释放信号量
        
        if (currentDistance < 30) {
            // 距离小于30cm时执行避障操作
            currentDistance = 50.0; // 重置距离值
            osThreadSuspend(id2); // 暂停测距任务
            osMutexAcquire(g_oledMutex, osWaitForever);
            OledFillScreen(0);
            OledShowString(20, 2, "WARNING!", 1);
            osMutexRelease(g_oledMutex);
            SetPCA9555GpioValue(PCA9555_PART1_OUTPUT, GREEN_LED);
            car_b();    // 后退
            TaskMsleep(300);   // 延时0.3秒

            // 只在遇到障碍时切换转向
            if (turn_flag == 0) {
                float start_yaw = GetYaw();
                while ((GetYaw() - start_yaw) < YAW ) {
                    Lsm_Get_RawAcc();
                    car_turnl();
                    turn_flag = 1;
                }
            } else if (turn_flag == 1) {
                float start_yaw = GetYaw();
                while ((start_yaw - GetYaw()) < YAW ) {
                    Lsm_Get_RawAcc();
                    car_turnr();
                    turn_flag = 0;
                }
            }
            car_s();  // 停止
            osThreadResume(id2); // 恢复测距任务
        } else {
            // 没有障碍时直行
            car_f();  
            SetPCA9555GpioValue(PCA9555_PART1_OUTPUT, WHITE_LED);   // 前进，白灯
            osMutexAcquire(g_oledMutex, osWaitForever);
            OledFillScreen(0);
            osMutexRelease(g_oledMutex);

            // 不要重置 turn_flag
            // turn_flag = 0;
        }
        osDelay(50);           // 防止循环过快
    }
}


float GetDistance(void) {
    static unsigned long start_time = 0, time = 0;
    float distance = 0.0;
    IotGpioValue value = IOT_GPIO_VALUE0;
    unsigned int flag = 0;
    
    // 触发超声波传感器
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7, IOT_GPIO_VALUE1);
    hi_udelay(DELAY_US20);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7, IOT_GPIO_VALUE0);
    
    // 计算距离
    while (1) {
        IoTGpioGetInputVal(IOT_IO_NAME_GPIO_8, &value);
        if (value == IOT_GPIO_VALUE1 && flag == 0) {
            start_time = hi_get_us();
            flag = 1;
        }
        if (value == IOT_GPIO_VALUE0 && flag == 1) {
            time = hi_get_us() - start_time;
            break;
        }
    }
    distance = time * 0.034 / 2;

    
    // 更新全局距离变量（加锁保护）
    osSemaphoreAcquire(g_distanceSemaphore, osWaitForever);
    g_distance = distance;
    osSemaphoreRelease(g_distanceSemaphore);
    
    return distance;
}

void TraColorLampControl(void) {
    PCA9555Init();
    SetPCA9555GpioValue(PCA9555_PART1_IODIR, PCA9555_OUTPUT);
    SetPCA9555GpioValue(PCA9555_PART1_OUTPUT, LED_OFF);
    LSM6DS_Init();
}

void Hcsr04SampleTask(void) {
    printf("Hcsr04SampleTask init\r\n");
    Hcsr04Init();
    while (1) {
        GetDistance();
        osDelay(DELAY_MS10);
    }
}

void CW2015Task(void) {
    static char line[32] = {0};
    CW2015Init();
    // OledInit(); // 删除多余初始化
    // OledFillScreen(0); // 删除多余清屏
    while (1) {
        float currentDistance = 0.0;
        osSemaphoreAcquire(g_distanceSemaphore, osWaitForever);
        currentDistance = g_distance;
        osSemaphoreRelease(g_distanceSemaphore);
        
        
        TaskMsleep(2000);
        osMutexAcquire(g_oledMutex, osWaitForever);
        OledShowString(10, 10, line, 1);
        osMutexRelease(g_oledMutex);
        osDelay(500);
    }
}

void LedControlTask(void) {
    osThreadAttr_t attr;
    Hcsr04Init();
    IoTWatchDogDisable();
    
    // 创建信号量
    g_distanceSemaphore = osSemaphoreNew(1, 1, NULL);
    if (g_distanceSemaphore == NULL) {
        printf("Failed to create distance semaphore!\n");
        return;
    }
    
    // 创建LED控制任务
    attr.name = "LedExampleEntry";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 5;
    attr.priority = osPriorityNormal;
    id1 = osThreadNew((osThreadFunc_t)LedExampleEntry, NULL, &attr);
    if (id1 == NULL) {
        printf("[LedExample] Failed to create LedTask!\n");
    }
    
    // 创建测距任务
    attr.name = "Hcsr04SampleTask";
    id2 = osThreadNew((osThreadFunc_t)Hcsr04SampleTask, NULL, &attr);
    if (id2 == NULL) {
        printf("[Hcsr04SampleTask] Failed to create Hcsr04SampleTask!\n");
    }
    
    // 创建显示任务
    attr.name = "CW2015Task";
    id3 = osThreadNew((osThreadFunc_t)CW2015Task, NULL, &attr);
    if (id3 == NULL) {
        printf("[CW2015Task] Failed to create CW2015Task!\n");
    }
}

void SetMode(void)
{
    if(mode == 0) {
        car_s();
        //灯灭
        SetPCA9555GpioValue(PCA9555_PART1_OUTPUT, LED_OFF);
        //显示屏清屏
        OledFillScreen(0);
        osThreadTerminate(id1);
        osThreadTerminate(id2);
        osThreadTerminate(id3);
        S92RInit();
        GA12N20Init();
    } else if (mode == 1) {
        LedControlTask();
    }
}

// 记录函数
static void RecordInfoHistory(CmdType type, int param)
{
    unsigned int now = hi_get_us();
    unsigned int exec_time_ms = 0;
    if (last_record_time != 0) {
        exec_time_ms = (now - last_record_time) / 1000;
    }
    last_record_time = now;

    InfoHistoryStruct *info = NULL;
    int *cnt = NULL;

    if (record == 1) {
        if (g_info_history_cnt1 >= INFO_HISTORY_MAX) return;
        info = &g_info_history1[g_info_history_cnt1];
        cnt = &g_info_history_cnt1;
    } else if (record == 2) {
        if (g_info_history_cnt2 >= INFO_HISTORY_MAX) return;
        info = &g_info_history2[g_info_history_cnt2];
        cnt = &g_info_history_cnt2;
    } else {
        return;
    }

    info->type = type;
    info->param = param;
    info->exec_time_ms = exec_time_ms;
    (*cnt)++;
}

// 清空历史记录
static void ClearInfoHistory(int which)
{
    if (which == 1) {
        memset(g_info_history1, 0, sizeof(g_info_history1));
        g_info_history_cnt1 = 0;
    } else if (which == 2) {
        memset(g_info_history2, 0, sizeof(g_info_history2));
        g_info_history_cnt2 = 0;
    }
}

// 回放历史记录
static void ReplayInfoHistory(int which)
{
    InfoHistoryStruct *history = NULL;
    int cnt = 0;
    if (which == 1) {
        history = g_info_history1;
        cnt = g_info_history_cnt1;
    } else if (which == 2) {
        history = g_info_history2;
        cnt = g_info_history_cnt2;
    } else {
        return;
    }
    printf("开始回放结构化历史指令%d，共%d条\n", which, cnt);
    char progress_str[32];
    for (int i = 0; i < cnt; i++) {
        // 上报进度
        snprintf(progress_str, sizeof(progress_str), "%d/%d", i + 1, cnt);
        IotPublishSample(progress_str);

        InfoHistoryStruct *info = &history[i];
        if (info->type == CMD_DIRECTION) {
            switch (info->param) {
                case 0: car_forward(); break;
                case 1: car_backward(); break;
                case 2: car_left(); break;
                case 3: car_right(); break;
                case 4: car_stop(); break;
            }
        } else if (info->type == CMD_ENGINE) {
            switch (info->param) {
                case 0: RegressMiddle(); break;
                case 1: EngineTurnLeft(); break;
                case 2: EngineTurnRight(); break;
            }
        }
        if (info->exec_time_ms > 0) {
            TaskMsleep(info->exec_time_ms);
        }
    }
}

// 主动上报时调用
// IotPublishSample(NULL);
void RecordControl(void)
{
    if (record == 0) {
        // 关闭记录
        last_record_time = 0;
    } else if (record == 1) {
        // 开启记录1，先清空
        ClearInfoHistory(1);
        last_record_time = hi_get_us();
    } else if (record == 2) {
        // 开启记录2，先清空
        ClearInfoHistory(2);
        last_record_time = hi_get_us();
    } else if (record == 3) {
        // 清空所有
        ClearInfoHistory(1);
        ClearInfoHistory(2);
        last_record_time = 0;
    }
}

// 读取记录控制函数
void ReadRecord(void)
{
    if (reading == 1) {
        ReplayInfoHistory(1);
    } else if (reading == 2) {
        ReplayInfoHistory(2);
    }
}


void TrafficLightMsgRcvCallBack(char *payload)
{
    printf("PAYLOAD:%s\r\n", payload);
    if (strstr(payload, CONTROL_MODE) != NULL) {
        if (strstr(payload, CONTROL_MODE_SETPATH) != NULL ) { 
            mode = 0;
        } else if (strstr(payload, CONTROL_MODE_AUTOPATH) != NULL) { 
            mode = 1;
        }
        SetMode();
    }
    // 只要是方向或舵机指令且为手动模式，先执行动作，再记录payload
    if ((strstr(payload, CONTROL_DIRECTION) != NULL || strstr(payload, CONTROL_ENGINE) != NULL) && mode == 0) {
        // 方向控制
        if (strstr(payload, CONTROL_DIRECTION) != NULL && mode == 0) {
            if (strstr(payload, CONTROL_DIRECTION_FORWARD) != NULL) {
                direction = 0; car_forward();
                if (record == 1 || record == 2) RecordInfoHistory(CMD_DIRECTION, 0);
            } else if (strstr(payload, CONTROL_DIRECTION_BACKWARD) != NULL) {
                direction = 1; car_backward();
                if (record == 1 || record == 2) RecordInfoHistory(CMD_DIRECTION, 1);
            } else if (strstr(payload, CONTROL_DIRECTION_LEFT) != NULL) {
                direction = 2; car_left();
                if (record == 1 || record == 2) RecordInfoHistory(CMD_DIRECTION, 2);
            } else if (strstr(payload, CONTROL_DIRECTION_RIGHT) != NULL) {
                direction = 3; car_right();
                if (record == 1 || record == 2) RecordInfoHistory(CMD_DIRECTION, 3);
            } else if (strstr(payload, CONTROL_DIRECTION_STOP) != NULL) {
                direction = 4; car_stop();
                if (record == 1 || record == 2) RecordInfoHistory(CMD_DIRECTION, 4);
            }
        }
        // 舵机控制
        if (strstr(payload, CONTROL_ENGINE) != NULL && mode == 0) {
            if (strstr(payload, CONTROL_ENGINE_MIDDLE) != NULL) {
                engine = 0; RegressMiddle();
                if (record == 1 || record == 2) RecordInfoHistory(CMD_ENGINE, 0);
            } else if (strstr(payload, CONTROL_ENGINE_LEFT) != NULL) {
                engine = 1; EngineTurnLeft();
                if (record == 1 || record == 2) RecordInfoHistory(CMD_ENGINE, 1);
            } else if (strstr(payload, CONTROL_ENGINE_RIGHT) != NULL) {
                engine = 2; EngineTurnRight();
                if (record == 1 || record == 2) RecordInfoHistory(CMD_ENGINE, 2);
            }
        }
    }
    if(strstr(payload, CONTROL_RECORD) != NULL && mode == 0) {
        if (strstr(payload, CONTROL_RECORD_OFF) != NULL) {
            record = 0; // 关闭记录
        } else if (strstr(payload, CONTROL_RECORD_ON_1) != NULL) {
            record = 1; // 开启记录1
        } else if (strstr(payload, CONTROL_RECORD_ON_2) != NULL) {
            record = 2; // 开启记录2
        } else if (strstr(payload, CONTROL_RECORD_CLEAN) != NULL) {
            record = 3; // 清除记录
        }
        RecordControl(); // 控制记录
    }
    if (strstr(payload, CONTROL_READING) != NULL && mode == 0) {
        if (strstr(payload, CONTROL_READING_OFF) != NULL) {
            reading = 0; // 关闭复现记录
        } else if (strstr(payload, CONTROL_READING_ON1) != NULL) {
            reading = 1; // 复现记录1
        } else if (strstr(payload, CONTROL_READING_ON2) != NULL) {
            reading = 2; // 复现记录2   
        }
        osThreadSuspend(id4);// 暂停任务，等待复现完成
        ReadRecord();
        osThreadResume(id4); // 恢复任务
    }
}

// /< this is the callback function, set to the mqtt, and if any messages come, it will be called
// /< The payload here is the json string
static void DemoMsgRcvCallBack(int qos, char *topic, char *payload)
{
    const char *requesID;
    char *tmp;
    IoTCmdResp resp;
    printf("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    /* app 下发的操作 */
    TrafficLightMsgRcvCallBack(payload);
    tmp = strstr(topic, CN_COMMAND_INDEX);
    if (tmp != NULL) {
        // /< now you could deal your own works here --THE COMMAND FROM THE PLATFORM
        // /< now er roport the command execute result to the platform
        requesID = tmp + strlen(CN_COMMAND_INDEX);
        resp.requestID = requesID;
        resp.respName = NULL;
        resp.retCode = 0;   ////< which means 0 success and others failed
        resp.paras = NULL;
        (void)IoTProfileCmdResp(CONFIG_DEVICE_PWD, &resp);
    }
}

/* traffic light:1.control module */
void IotPublishSample(const char* progress)
{
    IoTProfileService service;
    IoTProfileKV property;

    if (progress != NULL) {
        // 只上报进度
        memset_s(&property, sizeof(property), 0, sizeof(property));
        property.type = EN_IOT_DATATYPE_STRING;
        property.key = "progress";
        property.value = progress;
        memset_s(&service, sizeof(service), 0, sizeof(service));
        service.serviceID = "Control";
        service.serviceProperty = &property;
        IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
        return;
    }

    // 原有属性上报
    printf("mode\r\n");
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "mode";
    if (mode == 0) {
        property.value = CONTROL_MODE_SETPATH ;
    } else {
        property.value = CONTROL_MODE_AUTOPATH;
    }
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "Control";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

    printf("direction\r\n");
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "direction";
    if (direction == 0) {
        property.value = CONTROL_DIRECTION_FORWARD;
    } else if (direction == 1) {
        property.value = CONTROL_DIRECTION_BACKWARD;
    } else if (direction == 2) {
        property.value = CONTROL_DIRECTION_LEFT;
    } else if (direction == 3) {
        property.value = CONTROL_DIRECTION_RIGHT;
    } else if (direction == 4) {
        property.value = CONTROL_DIRECTION_STOP;
    }
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

    printf("engine\r\n");
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "engine";
    if (engine == 0) {
        property.value = CONTROL_ENGINE_MIDDLE;
    } else if (engine == 1) {
        property.value = CONTROL_ENGINE_LEFT;
    } else if (engine == 2) {
        property.value = CONTROL_ENGINE_RIGHT;
    }
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

    printf("record\r\n");
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "record";
    if (record == 0) {
        property.value = CONTROL_RECORD_OFF;
    } else if (record == 1) {
        property.value = CONTROL_RECORD_ON_1;
    } else if (record == 2) {
        property.value = CONTROL_RECORD_ON_2;
    }
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

    printf("reading\r\n");
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "reading";
    if (reading == 0) {
        property.value = CONTROL_READING_OFF;
    } else if (reading == 1) {
        property.value = CONTROL_READING_ON1;
    } else if (reading == 2) {
        property.value = CONTROL_READING_ON2;
    }
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

    printf("IotPublishSample end\r\n");
}

// /< this is the demo main task entry,here we will set the wifi/cjson/mqtt ready ,and
// /< wait if any work to do in the while
static void DemoEntry(void)
{
    S92RInit();
    GA12N20Init();
    Hcsr04Init();

    ConnectToHotspot();
    CJsonInit();
    IoTMain();
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    TaskMsleep(30000); // 30000 = 3s连接华为云
/* 主动上报 */
    while (1) {
        // here you could add your own works here--we report the data to the IoTplatform
        TaskMsleep(TASK_SLEEP_1000MS);
        // know we report the data to the iot platform
        IotPublishSample(NULL);
    }
}

// This is the demo entry, we create a task here, and all the works has been done in the demo_entry
#define CN_IOT_TASK_STACKSIZE  0x1000
#define CN_IOT_TASK_PRIOR 30
#define CN_IOT_TASK_NAME "IOTDEMO"
static void AppDemoIot(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();
    attr.name = "IOTDEMO";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CN_IOT_TASK_STACKSIZE*5;
    attr.priority = CN_IOT_TASK_PRIOR;
    id4 =osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr);
    if (id4 == NULL) {
        printf("[TrafficLight] Failed to create IOTDEMO!\n");
    }
}

SYS_RUN(AppDemoIot);