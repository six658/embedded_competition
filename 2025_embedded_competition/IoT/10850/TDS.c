// TDS.c
#include "TDS.h"
#include "wifiiot_adc.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include <math.h>
#include "buzzer.h"
// 添加缺失的宏定义
#define VREF             3.3f           // 参考电压3.3V
#define ADC_RESOLUTION   4096           // 12位ADC (2^12 = 4096)
#define KVALUE           1.0f           // TDS传感器校准系数

// TDS传感器：使用GPIO7 (对应IO07)
#define TDS_ADC_CHANNEL  WIFI_IOT_ADC_CHANNEL_3  
#define TDS_GPIO_PIN     WIFI_IOT_IO_NAME_GPIO_7  
#define VREF             3.3f                   
#define KVALUE           1.0f                   

void TDS_Init(void) {
    GpioInit();
    
    // 配置GPIO7为普通输入模式（如果需要读取模拟值）
    IoSetFunc(TDS_GPIO_PIN, WIFI_IOT_IO_FUNC_GPIO_7_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_7, WIFI_IOT_GPIO_DIR_IN);
}

float TDS_GetValue(void) {
    uint16_t adcValue = 0;
    float voltage = 0.0f;
    float tdsValue = 0.0f;
    
    // 读取ADC值
    if (AdcRead(TDS_ADC_CHANNEL, &adcValue, WIFI_IOT_ADC_EQU_MODEL_8, 
                WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0) != 0) {
        return 0.0f;  // 读取失败返回0
    }
    
    // 计算电压
    voltage = adcValue * (VREF / ADC_RESOLUTION);
    
    // 计算TDS值(ppm)
    tdsValue = (133.42 * pow(voltage, 3) - 255.86 * pow(voltage, 2) + 857.39 * voltage) * KVALUE;
    
    // 限制最大值
    if (tdsValue > 2000) {
        tdsValue = 2000;
    }
    
    return tdsValue;
}