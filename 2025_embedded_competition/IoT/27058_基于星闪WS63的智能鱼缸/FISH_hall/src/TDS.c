#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_errno.h"
#include "wifiiot_adc.h"

/***** 获取电压值函数 *****/
float Get_IO9_Voltage(void)
{
    unsigned short tempdata;

    AdcRead(WIFI_IOT_ADC_CHANNEL_4, &tempdata, WIFI_IOT_ADC_EQU_MODEL_8, WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
	
	return (float)tempdata * 1.8 * 4 / 4096.0;
}

float TDSTask(void)
{
    float voltage;
    float TDS;
    //浮空，让按键未按下时GPIO_9保持无状态
    IoSetPull(WIFI_IOT_IO_NAME_GPIO_9, WIFI_IOT_IO_PULL_NONE);
    //获取电压值
    voltage = Get_IO9_Voltage();
    
    TDS = 66.71 * voltage * voltage * voltage -127.93 * voltage * voltage + 428.7 * voltage;
    
    return TDS;
}
