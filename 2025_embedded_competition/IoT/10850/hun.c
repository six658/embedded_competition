// hun.c 修正版（以常见浊度传感器校准为例，需根据实际传感器调整公式）
#include "hun.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_adc.h"
#include "los_task.h" 
#include "sensor_config.h" // 添加这一行

// 浊度传感器引脚/通道（根据实际接线调整）
#define TURBIDITY_PIN      WIFI_IOT_IO_NAME_GPIO_14
#define TURBIDITY_CHANNEL  WIFI_IOT_ADC_CHANNEL_6  
#define SAMPLE_TIMES       20  // 增加采样次数，提高稳定性

static uint16_t Read_ADC(void) {
    uint16_t adcValue = 0;
    AdcRead(TURBIDITY_CHANNEL, &adcValue, WIFI_IOT_ADC_EQU_MODEL_8, 
            WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
    return adcValue;
}

void TS_Init(void) {
    GpioInit();
    IoSetFunc(TURBIDITY_PIN, WIFI_IOT_IO_FUNC_GPIO_14_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_14, WIFI_IOT_GPIO_DIR_IN);
}

float TS_GetData(void) {
    float voltage = 0;
    float turbidity = 0;
    uint16_t adcValue = 0;
    uint32_t sum = 0;

    // 多次采样平均，降低噪声
    for (int i = 0; i < SAMPLE_TIMES; i++) {
        adcValue = Read_ADC();
        sum += adcValue;
        LOS_TaskDelay(10); 
    }
    adcValue = sum / SAMPLE_TIMES;

    voltage = adcValue * (VREF / ADC_RESOLUTION);

    // 示例校准公式（需用标准浊度液标定！）
    // 假设：电压与浊度呈线性，0V对应0NTU，3.3V对应100NTU
    turbidity = (voltage / 3.3f) * 100.0f;  

    // 过滤异常值
    if (turbidity < 0 || turbidity > 100) {
        return 0.0f;
    }
    return turbidity;
}