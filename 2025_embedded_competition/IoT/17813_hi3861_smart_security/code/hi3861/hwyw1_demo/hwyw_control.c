






#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio_ex.h"
#include "iot_i2c.h"
#include "iot_gpio.h"
#include "iot_errno.h"
#include "iot_watchdog.h"
#include "hi_errno.h"
#include "hi_i2c.h"
#include "oled_ssd1306.h"
#include "iot_pwm.h"
#include "iot_adc.h"
#include "hi_adc.h"
#include <stdbool.h>  // 提供 bool、true、false 的定义
#include "hi_io.h"
#include "hi_time.h"
#include "iot_gpio.h"
// 烟雾传感器相关宏定义
#define SMOKE_SENSOR_CHANNEL 3        // GPIO9对应ADC通道
#define SMOKE_THRESHOLD 2000          // 烟雾浓度阈值，需根据实际传感器校准
#define BUZZER_FREQ 2000              // 蜂鸣器频率(Hz)
#define BUZZER_DUTY_CYCLE 50          // 蜂鸣器占空比(%)
#define FREQ_TIME    400

// 红外传感器相关宏定义
#define HC_SR501_DETECT_GPIO  IOT_IO_NAME_GPIO_7  // 红外传感器GPIO引脚
#define REPORT_INTERVAL_US    50000  // 上报间隔：0.5秒 = 500,000微秒

// PWM相关宏定义
#define IOT_PWM_PORT_PWM0   0
#define IOT_PWM_PORT_PWM1   1
#define IOT_PWM_PORT_PWM2   2
#define IOT_PWM_PORT_PWM3   3
#define IOT_FREQ            2500
#define IOT_DUTY            50
#define COUNT               20

// I2C相关宏定义
#define IOT_I2C_IDX_BAUDRATE (400 * 1000)
#define CW2015_I2C_IDX 0
#define CW2015_READ_ADDR     (0xC5)
#define CW2015_WRITE_ADDR    (0xC4)
#define WRITELEN  2
#define CW2015_HIGHT_REGISTER 0x02
#define CW2015_LOW_REGISTER   0x03
#define CW2015_WAKE_REGISTER  0x0A
#define DELYA_US20            20

// 电机控制函数
void LeftWheelForword(void)
{
    IoTPwmStart(IOT_PWM_PORT_PWM2, IOT_DUTY, IOT_FREQ);
}

void LeftWheelBackword(void)
{
    IoTPwmStart(IOT_PWM_PORT_PWM3, IOT_DUTY, IOT_FREQ);
}

void LeftWheelStop(void)
{
    IoTPwmStop(IOT_PWM_PORT_PWM2);
    IoTPwmStop(IOT_PWM_PORT_PWM3);
}

void RightWheelForword(void)
{
    IoTPwmStart(IOT_PWM_PORT_PWM1, IOT_DUTY, IOT_FREQ);
}

void RightWheelBackword(void)
{
    IoTPwmStart(IOT_PWM_PORT_PWM0, IOT_DUTY, IOT_FREQ);
}

void RightWheelStop(void)
{
    IoTPwmStop(IOT_PWM_PORT_PWM0);
    IoTPwmStop(IOT_PWM_PORT_PWM1);
}

// 电机初始化
void GA12N20Init(void)
{
    // 左电机GPIO5,GPIO6初始化
    IoTGpioInit(IOT_IO_NAME_GPIO_5);
    IoTGpioInit(IOT_IO_NAME_GPIO_6);
    // 右电机GPIO9, GPIO10初始化
    IoTGpioInit(IOT_IO_NAME_GPIO_9);
    IoTGpioInit(IOT_IO_NAME_GPIO_10);

    // 设置管脚复用关系
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_PWM2_OUT);
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_PWM3_OUT);
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_PWM0_OUT);
    IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_PWM1_OUT);

    // 设置GPIO方向为输出
    IoTGpioSetDir(IOT_IO_NAME_GPIO_5, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_6, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_9, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_10, IOT_GPIO_DIR_OUT);

    // 初始化PWM
    IoTPwmInit(IOT_PWM_PORT_PWM2);
    IoTPwmInit(IOT_PWM_PORT_PWM3);
    IoTPwmInit(IOT_PWM_PORT_PWM0);
    IoTPwmInit(IOT_PWM_PORT_PWM1);

    // 电机停止状态
    RightWheelStop();
    LeftWheelStop();
}

// 舵机角度设置
void SetAngle(unsigned int duty)
{
    unsigned int time = FREQ_TIME;

    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_12, IOT_GPIO_VALUE1);
    hi_udelay(duty);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_12, IOT_GPIO_VALUE0);
    hi_udelay(time - duty);
}

// 蜂鸣器报警
void Ring(void)
{
    unsigned int angle = 200;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
}

// I2C设备初始化
void CW2015Init(void)
{
    /* 初始化I2C设备0，并指定波特率为400k */
    IoTI2cInit(CW2015_I2C_IDX, IOT_I2C_IDX_BAUDRATE);
    /* 设置I2C设备0的波特率为400k */
    IoTI2cSetBaudrate(CW2015_I2C_IDX, IOT_I2C_IDX_BAUDRATE);
    /* 设置GPIO13为I2C0_SDA */
    IoSetFunc(IOT_IO_NAME_GPIO_13, IOT_IO_FUNC_GPIO_13_I2C0_SDA);
    /* 设置GPIO14为I2C0_SCL */
    IoSetFunc(IOT_IO_NAME_GPIO_14, IOT_IO_FUNC_GPIO_14_I2C0_SCL);
}

// 烟雾传感器初始化
void SmokeSensorInit(void)
{
    // 初始化ADC通道用于读取烟雾传感器
    IoTGpioInit(IOT_IO_NAME_GPIO_9);
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_GPIO); // 先设置为普通GPIO
    IoTGpioSetDir(IOT_IO_NAME_GPIO_9, IOT_GPIO_DIR_IN);      // 设置为输入模式
}

// 读取烟雾浓度
uint32_t ReadSmokeConcentration(void)
{
    uint32_t adcValue = 0;
    // 读取ADC值
    if (IoTGpioGetInputVal(IOT_IO_NAME_GPIO_9, &adcValue) != IOT_SUCCESS) {
        printf("Failed to read ADC value\n");
        return 0;
    }
    
    // 转换为实际电压值 (假设参考电压为3.3V)
    float voltage = (float)adcValue * 3.3 / 4096.0;
    
    // 根据传感器特性转换为浓度值
    uint32_t concentration = (uint32_t)(voltage * 1000); // 示例转换，实际需校准
    
    return concentration;
}

// // 烟雾假定测试
// void SmokeDetectionTask(void)
// {
//     static char line2[32] = {0};
//     static bool current_state = false;     // 初始状态为0%
//     static uint32_t state_duration = 0;    // 状态持续时间
//     uint32_t simulated_concentration;      // 模拟浓度值
    
//     // 初始化相关模块
//     CW2015Init();
//     OledInit();
//     OledFillScreen(0);
    
//     // GPIO12实现蜂鸣器
//     IoTGpioInit(IOT_IO_NAME_GPIO_12);
//     IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_PWM3_OUT);
//     IoTGpioSetDir(IOT_IO_NAME_GPIO_12, IOT_GPIO_DIR_OUT);
//     IoTPwmInit(IOT_PWM_PORT_PWM3);
//     IoTPwmStop(IOT_PWM_PORT_PWM3);  // 确保初始状态为停止
    
//     while (1)
//     {
//         // 每10秒切换一次状态
//         if (state_duration >= 10000) {
//             current_state = !current_state;     // 切换状态
//             state_duration = 0;                // 重置持续时间
//             printf("状态切换为: %s\n", current_state ? "1%" : "0%");
//         }
        
//         // 设置模拟浓度值（当前状态为1时浓度为1%，否则为0%）
//         simulated_concentration = current_state ? 1 : 0;
//         bool isAlarm = (simulated_concentration > 0);  // 当浓度大于0时触发报警
        
//         // 上报数据到华为云
//         ReportSmokeToCloud(simulated_concentration, isAlarm);
        
//         // 判断是否大于0（即1%状态）
//         if (simulated_concentration > 0) {
//             // 触发蜂鸣器报警
//               for (int i = 0; i < 100; i += 1) {
//                 IoTPwmStart(IOT_PWM_PORT_PWM3, i, IOT_FREQ);
//             }
//             for (int i = 100; i > 0; i -= 1) {
//                 IoTPwmStart(IOT_PWM_PORT_PWM3, i, IOT_FREQ);
//                 usleep(1000);
//             }
//             printf("Smoke Alarm: Concentration is 1%%!\n");
//         } else {
//             // 停止蜂鸣器
//             IoTPwmStop(IOT_PWM_PORT_PWM3);
//             printf("Smoke Normal: Concentration is 0%%\n");
//         }
        
//         // 更新OLED显示
//         snprintf(line2, sizeof(line2), "Smoke: %d%%", simulated_concentration);
//         OledShowString(10, 5, line2, 1);
        
//         // 增加状态持续时间（1.5秒）
//         state_duration += 1500;
        
//         // 延时1.5秒
//         TaskMsleep(500);
//     }
// }

// 烟雾检测任务
void SmokeDetectionTask(void)
{
    static char line2[32] = {0};  
    
    // 初始化相关模块
    CW2015Init();
    OledInit();
    OledFillScreen(0);
    
    // GPIO12实现呼吸灯(蜂鸣器)
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_PWM3_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_12, IOT_GPIO_DIR_OUT);
    IoTPwmInit(IOT_PWM_PORT_PWM3);
    IoTPwmStart(IOT_PWM_PORT_PWM3, 0, IOT_FREQ);
    
    // 初始化烟雾传感器
    SmokeSensorInit();
    
    while (1)
    {
        // 读取当前烟雾浓度
        uint32_t concentration = ReadSmokeConcentration();
        printf("Smoke: %d\n", concentration);
        bool isAlarm = (concentration >= SMOKE_THRESHOLD);

        // 上报数据到华为云
        ReportSmokeToCloud(concentration, isAlarm);
        // 判断是否超过阈值
        if (concentration >= SMOKE_THRESHOLD) {
            // 超过阈值，触发蜂鸣器报警
            for (int i = 0; i < 100; i += 1) {
                IoTPwmStart(IOT_PWM_PORT_PWM3, i, IOT_FREQ);
            }
            for (int i = 100; i > 0; i -= 1) {
                IoTPwmStart(IOT_PWM_PORT_PWM3, i, IOT_FREQ);
                usleep(1000);
            }
            printf("Smoke Alarm: Concentration exceeded threshold!\n");
        } 
        else {
            IoTPwmStop(IOT_PWM_PORT_PWM3);
            printf("Smoke Normal\n");
            usleep(1000);
        }
        
        // 更新OLED显示
        snprintf(line2, sizeof(line2), "Smoke: %d%%", concentration);
        OledShowString(10, 5, line2, 1);
        
        IoTPwmStop(IOT_PWM_PORT_PWM3);
        TaskMsleep(5000);
    }
}

// 红外传感器初始化
void HCSR501Init(void)
{
    // 初始化GPIO作为输入（接收HC-SR501的检测信号）
    IoTGpioInit(HC_SR501_DETECT_GPIO);
    IoSetFunc(HC_SR501_DETECT_GPIO, IOT_IO_FUNC_GPIO_7_GPIO);
    IoTGpioSetDir(HC_SR501_DETECT_GPIO, IOT_GPIO_DIR_IN);
}

// 检测人体并更新OLED显示
void ReportHumanDetectionStatus(void)
{
    IotGpioValue gpioStatus;  // 使用正确的枚举类型
    char displayLine[32] = {0};
    
    // 读取HC-SR501的输出状态
    IoTGpioGetInputVal(HC_SR501_DETECT_GPIO, &gpioStatus);
    
    // 构建显示信息
    if (gpioStatus == IOT_GPIO_VALUE1) {  // 使用枚举值而不是硬编码1
        snprintf(displayLine, sizeof(displayLine), "Human Detected!");
    } else {
        snprintf(displayLine, sizeof(displayLine), "No Human       ");
    }
    
    // 更新OLED显示
    OledShowString(2, 1, displayLine, 1);
    printf("IR Sensor: %s\n", (gpioStatus == IOT_GPIO_VALUE1) ? "DETECTED" : "NONE");
}

// 红外检测任务
void HumanDetectionTask(void)
{   
    // 初始化相关模块
    HCSR501Init();  // 初始化HC-SR501传感器
    OledInit();
    CW2015Init();
    OledFillScreen(0);
    
    // 初始显示
    // char initLine[32] = "IR Detection Started";
    // OledShowString(2, 1, initLine, 1);
    // TaskMsleep(1000);  // 等待1秒，让用户看到初始信息
    
    while (1) {
        // 检测人体并更新OLED显示
        ReportHumanDetectionStatus();
        uint8_t current_status = 0;
        IoTGpioGetInputVal(HC_SR501_DETECT_GPIO, &current_status);
        bool isHumanDetected = (current_status == 1);

        // 上报数据到华为云
        ReportIRToCloud(isHumanDetected);

       
        TaskMsleep(1000);
    }
}

// 主入口函数
void SensorMonitoringSystemEntry(void)
{
    osThreadAttr_t smokeAttr, irAttr;
    IoTWatchDogDisable();
    
    // 初始化电机
    GA12N20Init();
    
    
    // 红外检测任务配置
    irAttr.stack_size = 1024 * 4; // 从3KB增加到4KB
    irAttr.name = "HumanDet";
    // 烟雾检测任务配置
    smokeAttr.name = "SmokeDetectionTask";
    smokeAttr.attr_bits = 0U;
    smokeAttr.cb_mem = NULL;
    smokeAttr.cb_size = 0U;
    smokeAttr.stack_mem = NULL;
    smokeAttr.stack_size = 1024 * 5; // 堆栈大小
    smokeAttr.priority = osPriorityNormal;
    
    // 红外检测任务配置
    irAttr.name = "HumanDetectionTask";
    irAttr.attr_bits = 0U;
    irAttr.cb_mem = NULL;
    irAttr.cb_size = 0U;
    irAttr.stack_mem = NULL;
    irAttr.stack_size = 1024 * 3; // 堆栈大小
    irAttr.priority = osPriorityNormal;
    
    // 创建烟雾检测任务
    if (osThreadNew((osThreadFunc_t)SmokeDetectionTask, NULL, &smokeAttr) == NULL) {
        printf("[SmokeTask] Failed to create SmokeDetectionTask!\n");
    }
    
    // 创建红外检测任务
    if (osThreadNew((osThreadFunc_t)HumanDetectionTask, NULL, &irAttr) == NULL) {
        printf("[IRTask] Failed to create HumanDetectionTask!\n");
    }
}

APP_FEATURE_INIT(SensorMonitoringSystemEntry);