/* mq2.c - 适配WS63开发板的MQ-2传感器驱动实现 */
#include "mq2.h"
#include "pinctrl.h"  // 添加或确认这个头文件包含

#ifndef HAL_PIO_FUNC_ANALOG
#define HAL_PIO_FUNC_ANALOG    2    // 按你的示例，模拟输入模式为2
#endif

#ifndef PIN_PULL_TYPE_UP
#define PIN_PULL_TYPE_UP       3    // 按你的示例，上拉为3
#endif

void mq2_adc_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next) 
{ 
     UNUSED(next);
    for (uint32_t i = 0; i < length; i++) {
        printf("channel: %d, voltage: %dmv\r\n", ch, buffer[i]);
    } 
}

void MQ2_Init(void)
{
    #if MODE
    {
		uapi_pin_init();
        /* 配置AO引脚为模拟输入模式 */
        uapi_pin_set_mode(GPIO_07, PIN_MODE_6);
        
        /* 初始化ADC */
        uapi_adc_init(ADC_CHANNEL);

		uapi_adc_init(ADC_CLOCK_500KHZ);
		uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);
		adc_scan_config_t config = {
		.type = 0,
		.freq = 1,
		};

		uapi_adc_auto_scan_ch_enable(ADC_CHANNEL_0, config, mq2_adc_callback);
    }
    #else
    {
        /* 配置DO引脚为数字输入，上拉 */
        uapi_pin_set_mode(MQ2_DO_GPIO_PIN, HAL_PIO_FUNC_GPIO);
        uapi_gpio_set_dir(MQ2_DO_GPIO_PIN, GPIO_DIRECTION_INPUT);
        uapi_pin_set_pull(MQ2_DO_GPIO_PIN, PIN_PULL_TYPE_UP);
    }
    #endif
}

#if MODE
uint16_t MQ2_ADC_Read(void)
{
    // 读取指定ADC通道的值
    return (uint16_t)hal_adc_get_funcs()->manual(ADC_CHANNEL);
}
#endif



uint16_t MQ2_GetData(void)
{
	#if MODE
	uint16_t  adcRaw = 0;
	uint32_t  tempData = 0;
	for (uint8_t i = 0; i < MQ2_READ_TIMES; i++)
	{
		adcRaw = MQ2_ADC_Read();
        printf("DEBUG: %u\n", adcRaw); // 打印每次ADC原始值
		tempData += MQ2_ADC_Read();
		osDelay(5);
	}

	tempData /= MQ2_READ_TIMES;
	return tempData;
	
	#else
	uint16_t tempData;
    tempData = !uapi_gpio_get_val(MQ2_DO_GPIO_PIN); // 用uapi_gpio_get_val替换
    return tempData;
	#endif
}

float MQ2_GetData_PPM(void)
{
	#if MODE
	float  tempData = 0;

	for (uint8_t i = 0; i < MQ2_READ_TIMES; i++)
	{
		tempData += MQ2_ADC_Read();
		osDelay(5);
	}
	tempData /= MQ2_READ_TIMES;
	
	float Vol = (tempData*5.0f/4096.0f);  // 假设ADC为12位(0-4095)
	float RS = (5.0f-Vol)/(Vol*0.5f);      // RL=0.5KΩ
	float R0 = 6.64f;                      // 在洁净空气中的电阻值
	
	float ppm = pow(11.5428f*R0/RS, 0.6549f); // 计算公式
	
	return ppm;
	#else
    	return 0.0f;
	#endif
}