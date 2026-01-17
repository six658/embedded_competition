#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "gpio.h"
#include "adc.h"
#include "adc_porting.h"
#include <stdint.h>
#define SAMPLE_CYCLES                   10   // 采样次数
#define ADC_IO                          7
#define ADC_PORT                        0
uint16_t adc_get_single_value(void)
{
    uint16_t voltage = 0;
    adc_port_read(3, &voltage);
    osal_printk("vol:%d",voltage);
    return voltage;
}

float ts_get_tb(void)
{
    static bool is_initialized = false;
    float TU=0.0;
    float TU_value=0.0;
    float TU_calibration=0.0;
    float temp_data=30.0;
    float K_Value=2047.19;
    if (!is_initialized) {
        uapi_pin_set_mode(10, HAL_PIO_FUNC_GPIO);
        uapi_gpio_set_dir(10, GPIO_DIRECTION_INPUT);
        uapi_adc_init(ADC_CLOCK_NONE);
        is_initialized = true;
    }
    
    float sum_voltage = 0;
    float tb;
    
    for (uint8_t i = 0; i < SAMPLE_CYCLES; i++) {
        sum_voltage += adc_get_single_value();
        osal_msleep(10);
    }
    
    float avg_voltage = sum_voltage / SAMPLE_CYCLES;
    float voltage = (avg_voltage / 4096.0) * 3.3;
    TU =(float) voltage; // 读取转换的AD值
	TU_calibration=-0.0192*(temp_data/10-25)+TU;
	TU_value=-865.68*TU_calibration + K_Value;
    tb=TU_value;
    if (tb < 35) {
        tb = 0;
    }
    
    return tb;
}

// 浮点数转整数格式化打印函数
void print_tb(float temp) {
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
    osal_printk("Turbidity: %d.%02d\r\n", int_part, decimal_part);
}