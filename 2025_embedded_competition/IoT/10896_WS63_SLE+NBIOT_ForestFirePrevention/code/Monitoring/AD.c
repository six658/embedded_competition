#include "cmsis_os2.h"
#include "app_init.h"
#include "pinctrl.h"
#include "gpio.h"
#include "osal_debug.h"
#include "adc.h"
#include "adc_porting.h"
#include "AD.h"
#include "tcxo.h"

void ADC_Init(void)
{
    uapi_tcxo_init();
    uapi_adc_init(ADC_CLOCK_500KHZ);
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);
}

unsigned short ADC_Read(uint8_t port, uint8_t frequency)
{
    uint32_t temp_val = 0;
    uint16_t voltage = 0;
    for (unsigned char i = 0; i < frequency; i++)
    {
        adc_port_read(port, &voltage);
        temp_val += voltage;
        uapi_tcxo_delay_ms(5);
    }
    return temp_val / frequency;
}
