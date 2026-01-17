#include "water.h"
#include "wifiiot_adc.h"
#include "wifiiot_errno.h"
#include <stdio.h>
#include <math.h>
#include "los_task.h"

// 水位传感器初始化
u8 WaterSensor_Init(void)
{
    // 配置GPIO（如果需要数字输入）
    GpioInit();
    IoSetFunc(WATER_GPIO, WIFI_IOT_IO_FUNC_GPIO_11_GPIO);
    GpioSetDir(WATER_GPIO, WIFI_IOT_GPIO_DIR_IN);
    
    // 初始化水泵
    Pump_Init();
    
    return 0;
}

// 初始化水泵
void Pump_Init(void)
{
    // 配置水泵控制引脚为输出模式
    IoSetFunc(PUMP_GPIO, WIFI_IOT_IO_FUNC_GPIO_14_GPIO);
    GpioSetDir(PUMP_GPIO, WIFI_IOT_GPIO_DIR_OUT);
    
    // 默认关闭水泵
    Pump_Control(0);
}

// 控制水泵开关
void Pump_Control(u8 state)
{
    if (state) {
        // 开启水泵
        GpioSetOutputVal(PUMP_GPIO, PUMP_ON_LEVEL);
        printf("开始喂水\n");
    } else {
        // 关闭水泵
        GpioSetOutputVal(PUMP_GPIO, PUMP_OFF_LEVEL);
        printf("停止喂水\n");
    }
}


// 获取水位高度(cm)
float WaterSensor_GetLevel(void)
{
    u16 adcValue = 0;
    u32 ret;
    float level = 0.0f;
    
    // 读取ADC值（多次采样取平均以提高精度）
    int sampleCount = 10;
    u16 adcSum = 0;
    
    for (int i = 0; i < sampleCount; i++) {
        ret = AdcRead(WATER_ADC_CHANNEL, &adcValue, WIFI_IOT_ADC_EQU_MODEL_8, 
                     WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0);
        if (ret == WIFI_IOT_SUCCESS) {
            adcSum += adcValue;
        }
        LOS_Msleep(10); // 10ms间隔
    }
    
    if (sampleCount > 0) {
        adcValue = adcSum / sampleCount;
    } else {
        return 0.0f; // 采样失败
    }
    
    // 映射ADC值到水位高度(cm)
    level = ((float)adcValue - CALIB_WATER_EMPTY) / (CALIB_WATER_FULL - CALIB_WATER_EMPTY) * 
            (WATER_LEVEL_MAX - WATER_LEVEL_MIN) + WATER_LEVEL_MIN;
    
    // 确保值在有效范围内
    if (level < WATER_LEVEL_MIN) level = WATER_LEVEL_MIN;
    if (level > WATER_LEVEL_MAX) level = WATER_LEVEL_MAX;
    
    return level;
}

// 获取水位状态
u8 Water_Status(void)
{
    float level = WaterSensor_GetLevel();
    
    if (level <= WATER_LEVEL_MIN) {
        return 0; // 缺水
    } else if (level < WATER_LOW_THRESHOLD) {
        return 1; // 缺水
    } else if (level < WATER_HIGH_THRESHOLD) {
        return 2; // 正常
    } else if (level < WATER_LEVEL_MAX) {
        return 3; // 正常
    } else {
        return 4; // 正常
    }
}
    