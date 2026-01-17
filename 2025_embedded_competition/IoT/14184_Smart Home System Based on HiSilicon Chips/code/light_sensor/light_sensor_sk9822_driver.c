#include <stdio.h>
#include <unistd.h>
#include "soc_osal.h"
#include "sence.h"
#include "adc_interface.h"  // 已修改
#include "sk9822_interface.h"  // 已修改

// 定义光线传感器 ADC 通道
#define LIGHT_SENSOR_ADC_CHANNEL 0

// 定义最大和最小 ADC 值，用于映射亮度
#define ADC_MAX_VALUE 4095
#define ADC_MIN_VALUE 0

// 定义最大和最小亮度
#define BRIGHTNESS_MAX 255
#define BRIGHTNESS_MIN 0

// 映射 ADC 值到亮度值
uint8_t map_adc_to_brightness(uint16_t adc_value) {
    // 确保 ADC 值在有效范围内
    if (adc_value > ADC_MAX_VALUE) {
        adc_value = ADC_MAX_VALUE;
    } else if (adc_value < ADC_MIN_VALUE) {
        adc_value = ADC_MIN_VALUE;
    }

    // 线性映射 ADC 值到亮度值
    return (uint8_t)((adc_value - ADC_MIN_VALUE) * (BRIGHTNESS_MAX - BRIGHTNESS_MIN) / (ADC_MAX_VALUE - ADC_MIN_VALUE) + BRIGHTNESS_MIN);
}

// 光线传感器控制 SK9822 灯带亮度任务
void light_sensor_sk9822_task(void) {
    while (1) {
        // 读取光线传感器的 ADC 值
        uint16_t adc_value = adc_read(LIGHT_SENSOR_ADC_CHANNEL);  // 假设存在 adc_read 函数

        // 映射 ADC 值到亮度值
        uint8_t brightness = map_adc_to_brightness(adc_value);

        // 设置 SK9822 灯带的亮度
        sk9822_set_brightness(brightness);

        // 打印调试信息
        osal_printk("Light sensor ADC value: %d, Set brightness: %d\n", adc_value, brightness);

        // 延迟一段时间，避免频繁读取
        osal_mdelay(100);
    }
}

// 初始化光线传感器控制 SK9822 灯带亮度功能
void light_sensor_sk9822_init(void) {
    // 创建任务
    osal_task_create("light_sensor_sk9822_task", light_sensor_sk9822_task, NULL, NULL, 1024, 15);
}