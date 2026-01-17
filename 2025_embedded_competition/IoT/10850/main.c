#include <stdio.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_gpio.h"
#include "water.h"
#include "hun.h"
#include "TDS.h"
#include "DS18B20.h"
#include "ph_sensor_demo.h"
#include "buzzer.h"
#include "motor.h"

// 传感器数据有效性阈值
#define TURBIDITY_MIN 0.0f     // 浊度最小值
#define TURBIDITY_MAX 100.0f   // 浊度最大值
#define TURBIDITY_ALERT_THRESHOLD 53.0f  // 浊度报警阈值
#define FILTER_SAMPLE_TIMES 10  // 增加滤波强度，从5次改为10次
#define CONTINUOUS_OVER_TIMES 5  // 增加连续超限次数，从3次改为5次

// 传感器初始化
static void Sensor_Init(void) {
    TDS_Init();
    WATER_Init();
    TS_Init();
    DS18B20_Init();
    PhSensorInit();
    BUZZER_Init();
    MotorInit();
    printf("=== 所有传感器初始化完成 ===\n");
}

// 数据滤波：滑动平均滤波
float Filter_Turbidity(float current_value) {
    static float history[FILTER_SAMPLE_TIMES] = {0};  // 存储最近10次数据
    static int index = 0;
    static float sum = 0;
    static int count = 0;

    // 移除最早的数据
    sum -= history[index];
    // 添加新数据
    history[index] = current_value;
    sum += current_value;
    // 更新索引
    index = (index + 1) % FILTER_SAMPLE_TIMES;
    // 更新有效数据计数
    if (count < FILTER_SAMPLE_TIMES) count++;

    // 返回平均值
    return sum / count;
}

// 主任务：轮询传感器 + 控制蜂鸣器
static void Sensor_Task(void *arg) {
    (void)arg;
    float temperature = -127.0f;
    float turbidity = 0.0f;
    float filtered_turbidity = 0.0f;
    float tdsValue = 0.0f;
    float waterHeight = 0.0f;
    float phValue = 0.0f;
    
    // 连续超限计数（用于防抖）
    uint8_t overThresholdCount = 0;
    const uint8_t REQUIRED_OVER_TIMES = CONTINUOUS_OVER_TIMES;  // 需要连续超过阈值的次数

    while (1) {
        // 1. 读取传感器数据
        temperature = DS18B20_GetTemp();
        turbidity = TS_GetData();
        filtered_turbidity = Filter_Turbidity(turbidity);  // 应用滤波
        tdsValue = TDS_GetValue();
        waterHeight = WATER_GetHeight();
        phValue = ReadPhValue();

        // 2. 数据校验与打印
        printf("=== 传感器数据 ===\n");
        
        // 温度校验 (-55~125°C)
        if (temperature < -55 || temperature > 125) {
            printf("温度: 无效 (%.2f °C)\n", temperature);
        } else {
            printf("温度: %.2f °C\n", temperature);
        }
        
        // 浊度校验 (0~100 NTU)
        if (turbidity < TURBIDITY_MIN || turbidity > TURBIDITY_MAX) {
            printf("浊度: 无效 (原始值: %.2f NTU, 滤波后: %.2f NTU)\n", 
                  turbidity, filtered_turbidity);
        } else {
            printf("浊度: %.2f NTU (滤波后: %.2f NTU)\n", 
                  turbidity, filtered_turbidity);
        }
        
        // TDS校验 (0~2000 ppm)
        if (tdsValue < 0 || tdsValue > 2000) {
            printf("TDS: 无效 (%.2f ppm)\n", tdsValue);
        } else {
            printf("TDS: %.2f ppm\n", tdsValue);
        }
        
        // 水位校验 (0~100 cm)
        if (waterHeight < 0 || waterHeight > 100) {
            printf("水位: 无效 (%.2f cm)\n", waterHeight);
        } else {
            printf("水位: %.2f cm\n", waterHeight);
        }
        
        // PH校验 (0~14)
        if (phValue < 0 || phValue > 14) {
            printf("PH值: 无效 (%.2f)\n", phValue);
        } else {
            printf("PH值: %.2f\n", phValue);
        }
        
        printf("=================\n");

        // 3. 蜂鸣器控制逻辑（仅浊度有效且连续超限才报警）
        printf("=== 连续超限次数: %d | 滤波后浊度: %.2f ===\n", 
               overThresholdCount, filtered_turbidity);
               
        // 浮点比较增加容差
        const float TOLERANCE = 0.0001f;
        if (filtered_turbidity > TURBIDITY_ALERT_THRESHOLD - TOLERANCE) {
            overThresholdCount++;
            printf("=== 浊度超过阈值: %.2f NTU (连续次数: %d) ===\n", 
                  filtered_turbidity, overThresholdCount);
            
            if (overThresholdCount >= REQUIRED_OVER_TIMES) {
                printf("=== 触发报警！浊度: %.2f NTU ===\n", filtered_turbidity);
                BUZZER_On();
            }
        } else {
            overThresholdCount = 0;
            printf("=== 浊度正常: %.2f NTU ===\n", filtered_turbidity);
            BUZZER_Off();
        }

        osDelay(1000); // 1秒采样一次
    }
}

// 应用入口
static void Main_Entry(void) {
    Sensor_Init();

    osThreadAttr_t attr = {
        .name = "SensorTask",
        .stack_size = 4096,
        .priority = osPriorityNormal
    };
    
    osThreadNew(Sensor_Task, NULL, &attr);
    printf("=== 水质监测系统启动完成 ===\n");
}

APP_FEATURE_INIT(Main_Entry);
