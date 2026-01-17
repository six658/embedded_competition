#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "gpio.h"
#include "adc.h"
#include "adc_porting.h"
#include <stdint.h>

#define SAMPLE_CYCLES                   10   // 采样次数

uint16_t adc_get_single(void);
float ph_get(void);
void print_tb(float temp);  // 新增函数声明

uint16_t adc_get_single(void)
{
    uint16_t voltage = 0;
    adc_port_read(2, &voltage);
    osal_printk("vol:%d",voltage);
    return voltage;
}

float ph_get(void)
{
    static bool is_initialized = false;
    
    if (!is_initialized) {
        uapi_pin_set_mode(9, HAL_PIO_FUNC_GPIO);
        uapi_gpio_set_dir(9, GPIO_DIRECTION_INPUT);
        uapi_adc_init(ADC_CLOCK_NONE);
        is_initialized = true;
    }
    
    float temp_data = 0;
    float ph;
    
    for (uint8_t i = 0; i < SAMPLE_CYCLES; i++) {
        temp_data += adc_get_single();
        osal_msleep(10);
    }
    
    float avg_voltage = temp_data / SAMPLE_CYCLES;
    float voltage = (avg_voltage / 4096.0) * 3.3;
    ph = -5.7541 * voltage + 14.654;
    
    if (ph > 35) {
        ph = 14.0;
    }
    if (ph < 0) {
        ph = 0;
    }
    
    return ph;
}

// 浮点数转整数格式化打印函数
void print_ph(float temp) {
    int int_part = (int)temp;
    int decimal_part = (int)((temp - int_part) * 100);
    
    // 边界值处理
    if (decimal_part >= 100) {
        decimal_part = 99;
        int_part++;
    } else if (decimal_part < 0) {
        decimal_part = 0;
    }
    
    // 使用整数格式打印（避免%f）
    osal_printk("PHDATA: %d.%02d\r\n", int_part, decimal_part);
}