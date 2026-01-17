#include "securec.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "debug_print.h"
#include "pinctrl.h"
#include "gpio.h"
#include "../common/common.h"
#include "tcxo.h"
#include "chip_core_irq.h"
#include "uart.h"
#include "My_function.h"
#include "string.h"
#include "adc.h"
#include "adc_porting.h"
#define Air_pump_open uapi_gpio_set_val(2, GPIO_LEVEL_HIGH);
#define Air_pump_off uapi_gpio_set_val(2, GPIO_LEVEL_LOW);

#define valve_open uapi_gpio_set_val(4, GPIO_LEVEL_HIGH);
#define valve_off uapi_gpio_set_val(4, GPIO_LEVEL_LOW);

#define TARGET_PRESSURE 180 // 目标加压值，单位mmHg
void Key_Init(gpio_callback_t Key1callback,gpio_callback_t Key2callback,gpio_callback_t Key3callback)
{
    uapi_pin_set_mode(5, PIN_MODE_4);
    uapi_pin_set_mode(6, PIN_MODE_0);
    uapi_pin_set_mode(13, PIN_MODE_0);

    uapi_pin_set_pull(5, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(6, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(13, PIN_PULL_TYPE_UP);

    uapi_gpio_set_dir(5, GPIO_DIRECTION_INPUT);  
    uapi_gpio_set_dir(6, GPIO_DIRECTION_INPUT);
    uapi_gpio_set_dir(13, GPIO_DIRECTION_INPUT);
    uapi_gpio_register_isr_func(5, GPIO_INTERRUPT_DEDGE, Key1callback);
    uapi_gpio_register_isr_func(6, GPIO_INTERRUPT_DEDGE, Key2callback);
    uapi_gpio_register_isr_func(13, GPIO_INTERRUPT_DEDGE, Key3callback);
}

void Blood_Init(void)
{
    uapi_pin_set_mode(2, PIN_MODE_0);
    uapi_pin_set_mode(4, PIN_MODE_2);

    uapi_gpio_set_dir(2, GPIO_DIRECTION_OUTPUT);  
    uapi_gpio_set_dir(4, GPIO_DIRECTION_OUTPUT);
    
    uapi_gpio_set_val(2, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(4, GPIO_LEVEL_LOW);//气泵和电磁阀都关闭

    uapi_adc_init(ADC_CLOCK_500KHZ);//初始化ADC
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);

}
    adc_scan_config_t config = {
        .type = 0,
        .freq = 1,
    }; 
uint16_t vol_mv;
void test_adc_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next) 
{ 
     UNUSED(next);
    for (uint32_t i = 0; i < length; i++) {
        osal_printk("channel: %d, voltage: %dmv\r\n", ch, buffer[i]);
        if(ch==5)
        {
            vol_mv=buffer[i];
        }
    } 
}

uint32_t Get_pressure_mmHg(void)
{
    // vol_mv 是从 ADC 获取到的电压值，单位 mV
    float pressure_mmhg = (float)vol_mv * 0.07996f; // 精确系数
    return (uint32_t)pressure_mmhg;
}

int Get_Blood_data(blood_pressure_data *data)
{  
    static uint8_t measure_sta=0;
    static uint32_t Old_pressure=0;
    static uint32_t pressure=0;
    static uint8_t low_pressure_num=0;
    switch (measure_sta)
    {
      case 0:
         Air_pump_open;valve_open;//打开气泵，打开阀门
         measure_sta=1;  
         osal_printk("sta0\r\n");    
        break;
      case 1: //加压到目标
         osal_printk("sta1\r\n");    
         uapi_adc_auto_scan_ch_enable(ADC_CHANNEL_5, config, test_adc_callback);
         uapi_adc_auto_scan_ch_disable(ADC_CHANNEL_5);
         pressure=Get_pressure_mmHg();
         osal_printk("pressure:%d mmhg\r\n",pressure);
         if(pressure>TARGET_PRESSURE)
         { 
            Old_pressure=pressure;
            measure_sta=2;
         }
        break;
       case 2:
         Air_pump_off;//关闭气泵缓慢放气
         osal_mdelay(1000);
         uapi_adc_auto_scan_ch_enable(ADC_CHANNEL_5, config, test_adc_callback);
         uapi_adc_auto_scan_ch_disable(ADC_CHANNEL_5);
         pressure=Get_pressure_mmHg();
         if(pressure>Old_pressure)
         {
             data->high_pressure=pressure;
             Old_pressure=pressure;
             measure_sta=3;
         }   
       break;
       case 3:
         valve_off;//快速放气
         uapi_adc_auto_scan_ch_enable(ADC_CHANNEL_5, config, test_adc_callback);
         uapi_adc_auto_scan_ch_disable(ADC_CHANNEL_5);
         pressure=Get_pressure_mmHg();
         if(pressure>Old_pressure)
         {
           low_pressure_num++; 
         }
         if(low_pressure_num>10)
         {
           measure_sta=4;
           data->low_pressure=pressure;
         }
     
        
       break;
        case 4:measure_sta=0;
            return _none;
        break;
    default:
        break;
    }
  
    return measure_blood_pressure;


}

// 累加和校验
static uint8_t calc_checksum(const uint8_t *data, size_t len)
{
    uint32_t sum = 0;
    for (size_t i = 0; i < len; i++) {
        sum += data[i];
    }
    return (uint8_t)sum; 
}

int Get_Body_Temp(uint8_t *data, size_t len, uint16_t *BodyTemp)
{
    if (data == NULL || len < 11) { 
        osal_printk("Rec_data_error.\r\n");
        return 0;
    }

    // 检查包头
    if (data[0] != 0xAA || data[1] != 0xA5) {
        osal_printk("Frame header error.\r\n");
        return 0;
    }
     // 检查包尾
    if (data[len - 1] != 0x55) {
        osal_printk("Frame tail error.\r\n");
        return 0;
    }

    // 校验和验证
    uint8_t calculated_checksum = calc_checksum(data + 2, len - 4); // 不包括包头和校验+尾
    uint8_t received_checksum = data[len - 2];

    if (calculated_checksum != received_checksum) {
        osal_printk("Checksum mismatch: expected 0x%02X, got 0x%02X\r\n",
                    calculated_checksum, received_checksum);
        return 0;
    }
    
     *BodyTemp=(data[5]<<8)|data[6];

    return 1;
}