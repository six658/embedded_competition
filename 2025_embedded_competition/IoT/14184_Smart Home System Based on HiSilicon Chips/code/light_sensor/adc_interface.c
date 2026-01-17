#include "adc_interface.h"
#include "soc_osal.h"
#include "pinctrl.h"
#include "adc.h"  // 假设存在系统 ADC 驱动头文件

// 定义光线传感器 ADC 通道
#define LIGHT_SENSOR_ADC_CHANNEL 0

// 初始化 ADC
void adc_init(void) {
    // 设置 ADC 引脚模式
    uapi_pin_set_mode(CONFIG_ADC_PIN, PIN_MODE_ADC);

    // 初始化 ADC
    adc_attr_t attr = {
       .resolution = ADC_RESOLUTION_12BIT,
       .reference = ADC_REFERENCE_VDD,
       .channel = LIGHT_SENSOR_ADC_CHANNEL
    };
    uapi_adc_init(&attr);
}

// 读取 ADC 值的函数
uint16_t adc_read(uint8_t channel) {
    uint16_t adc_value = 0;
    errcode_t ret = uapi_adc_read(channel, &adc_value);
    if (ret != ERRCODE_SUCC) {
        osal_printk("ADC read failed: %x\n", ret);
        return 0;
    }
    return adc_value;
}