#include "servo_control.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "iot_gpio_ex.h"
#include "hi_time.h"
#include "iot_profile.h"
#include "iot_main.h"
#include "iot_config.h"
#include "cmsis_os2.h"




// 舵机控制参数
#define MIN_PULSE_US   500     // 0°脉宽
#define MAX_PULSE_US  2500     // 180°脉宽
#define PWM_PERIOD_US 20000    // 20ms周期 (50Hz)
#define STEP_DELAY_US 5000     // 步进延时
#define ANGLE_STEP     5       // 角度步进值

// 全局状态变量
volatile uint8_t g_servoAngle = 0;    // 当前角度（中位）
volatile uint8_t g_feedCycles = 0;     // 待执行循环次数
volatile uint8_t g_isFeeding = 0;      // 喂食状态标志
osSemaphoreId_t g_feedDoneSem = NULL;

// PWM脉冲输出
static void OutputPulse(unsigned int pulseUs)
{
    uint64_t start_us = hi_get_us();

    IoTGpioSetOutputVal(SERVO_PWM_GPIO, IOT_GPIO_VALUE1);
    hi_udelay(pulseUs);

    IoTGpioSetOutputVal(SERVO_PWM_GPIO, IOT_GPIO_VALUE0);
    
    uint64_t elapsed = hi_get_us() - start_us;
    if (elapsed < PWM_PERIOD_US) {
        hi_udelay(PWM_PERIOD_US - elapsed);
    }
}

// 角度转脉宽
static unsigned int AngleToPulse(uint8_t angle)
{
    if (angle > 180) angle = 180;
    return MIN_PULSE_US + (angle * (MAX_PULSE_US - MIN_PULSE_US)) / 180;
}

// 舵机初始化
void Servo_Init(void)
{
    printf("[SERVO] Initializing servo...\n");
    
    // GPIO配置
    IoTGpioInit(SERVO_PWM_GPIO);
    IoSetFunc(SERVO_PWM_GPIO, SERVO_PWM_FUNC);
    IoTGpioSetDir(SERVO_PWM_GPIO, IOT_GPIO_DIR_OUT);
    
    // 归中初始化
    for (int i = 0; i < 50; i++) {
        OutputPulse(AngleToPulse(0));
    }
    
    g_servoAngle = 0;

    if (g_feedDoneSem == NULL) {
        osSemaphoreAttr_t attr = {
            .name = "FeedDoneSem"
        };
        g_feedDoneSem = osSemaphoreNew(1, 0, &attr); // 初始为0
    }

    printf("[SERVO] Initialization complete. Current angle: %d°\n", g_servoAngle);
}

// 设置舵机角度
void SetServoAngle(uint8_t angle)
{
    if (angle > 180) angle = 180;
    
    // 计算从当前位置到目标位置的步数
    uint8_t start = g_servoAngle;
    uint8_t end = angle;
    int8_t step = (end > start) ? 1 : -1;
    
    for (uint8_t pos = start; pos != end; pos += step) {
        OutputPulse(AngleToPulse(pos));
        g_servoAngle = pos;
        hi_udelay(STEP_DELAY_US);
    }
    
    // 确保达到最终位置
    OutputPulse(AngleToPulse(end));
    g_servoAngle = end;
    
    printf("[SERVO] Moved to %d°\n", end);
}

// 单次喂食循环 (0°→180°→0°)
static void FeedCycle(void)
{
    g_isFeeding = 1;
    
    // 0°→180°
    for (uint8_t angle = 0; angle <= 180; angle += ANGLE_STEP) {
        SetServoAngle(angle);
        hi_udelay(STEP_DELAY_US);
    }
    
    // 180°→0°
    for (uint8_t angle = 180; angle > 0; angle -= ANGLE_STEP) {
        SetServoAngle(angle);
        hi_udelay(STEP_DELAY_US);
    }
    
    // 归位
    SetServoAngle(0);
    g_isFeeding = 0;
}

// 喂食任务函数
static void FeedTask(void *arg)
{
    (void)arg;
    
    for (int i = 0; i < g_feedCycles; i++) {
        printf("[SERVO] Running cycle %d/%d\n", i + 1, g_feedCycles);
        FeedCycle();
    }
    
    // 上报完成状态
    ReportServoStatus("Completed");
    printf("[SERVO] Feed cycle completed\n");
    
    g_feedCycles = 0;

    // ✅ 通知任务完成
    if (g_feedDoneSem) {
        osSemaphoreRelease(g_feedDoneSem);
    }

    
    // 删除自己（任务完成后自动清理）
    osThreadTerminate(osThreadGetId());
}

// 执行喂食循环
void StartFeedCycle(uint8_t cycles)
{
    if (g_isFeeding) {
        printf("[SERVO] Feed already in progress\n");
        return;
    }
    
    if (cycles == 0) cycles = 1;
    g_feedCycles = cycles;
    
    printf("[SERVO] Starting feed cycle (%d times)\n", cycles);
    
    // 创建独立任务执行喂食循环
    osThreadAttr_t attr = {
        .name = "FeedTask",
        .stack_size = 2048,
        .priority = osPriorityNormal,
    };
    
    osThreadNew(FeedTask, NULL, &attr);
}

// 云平台控制接口
void CloudControlServo(char *payload)
{
    if (strstr(payload, "StartFeed") != NULL) {
        // 解析循环次数 (默认为5)
        char *cyclePtr = strstr(payload, "Cycles=");
        uint8_t cycles = 1;
        
        if (cyclePtr) {
            cycles = atoi(cyclePtr + 7);
            if (cycles < 1) cycles = 1;
            if (cycles > 10) cycles = 10; // 安全限制
        }
        
        StartFeedCycle(cycles);
        ReportServoStatus("Running");
    }
    else if (strstr(payload, "SetAngle") != NULL) {
        // 解析目标角度
        char *anglePtr = strstr(payload, "Angle=");
        if (anglePtr) {
            uint8_t angle = atoi(anglePtr + 6);
            SetServoAngle(angle);
            ReportServoStatus("AngleSet");
        }
    }
}

// 上报舵机状态到云平台（只上报 FeedStatus）
void ReportServoStatus(const char *status)
{
    IoTProfileService service;
    IoTProfileKV kvStatus;
    IoTProfileKV kvAngle;

    // 设置 FeedStatus 字段
    kvStatus.key = "FeedStatus";
    kvStatus.strValue = (char *)status;
    kvStatus.type = EN_IOT_DATATYPE_STRING;
    kvStatus.nxt = &kvAngle;

    // 设置 CurrentAngle 字段（使用 int 类型，避免字符串格式化）
    kvAngle.key = "CurrentAngle";
    kvAngle.iValue = g_servoAngle;
    kvAngle.type = EN_IOT_DATATYPE_INT;  // <== 修改这里
    kvAngle.nxt = NULL;

    service.serviceID = "ServoControl";
    service.eventTime = NULL;
    service.serviceProperty = &kvStatus;
    service.nxt = NULL;

    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
}
