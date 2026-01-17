/* water.c */
#include "water.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_adc.h"

// 水位传感器：使用GPIO13 (对应IO13，开发板ADC引脚)
#define WATER_PIN       WIFI_IOT_IO_NAME_GPIO_13
#define WATER_CHANNEL   WIFI_IOT_ADC_CHANNEL_5  

// 读取ADC值
static uint16_t Read_ADC(void) {
    uint16_t adcValue = 0;
    AdcRead(WATER_CHANNEL, &adcValue, WIFI_IOT_ADC_EQU_MODEL_8, 
            WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
    return adcValue;
}

// 初始化水位传感器
void WATER_Init(void) {
    GpioInit();
    // 配置水位传感器引脚为GPIO模式（ADC自动处理）
    IoSetFunc(WATER_PIN, WIFI_IOT_IO_FUNC_GPIO_13_GPIO);
    
    if (MODE == 0) {  // 数字模式
        GpioSetDir(WIFI_IOT_GPIO_IDX_13, WIFI_IOT_GPIO_DIR_IN);
    }
}

// 获取水位高度
float WATER_GetHeight(void) {
    if (MODE == 0) {  // 数字模式
        // 直接读取GPIO值（0或1）
        WifiIotGpioValue value;
        GpioGetInputVal(WIFI_IOT_GPIO_IDX_13, &value);
        return (float)value;
    } else {
        // 模拟模式下读取ADC值并转换为高度
        uint16_t adcValue = Read_ADC();
        float voltage = adcValue * (VREF / ADC_RESOLUTION);
        
        // 假设3.3V对应100厘米（根据传感器特性调整）
        float height = voltage * 100.0f / 3.3f;  
        return height < 0 ? 0 : height;
    }
}