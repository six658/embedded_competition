#include <stdio.h>

#include <unistd.h>
#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_time.h"
#include "iot_watchdog.h"
#include "hx711.h"


#define GapValue 403.9655
#define IOT_GPIO_OUTX_7 7
#define IOT_GPIO_IDX_8 8


int flag_y;
unsigned long HX711_Buffer;
unsigned long Weight_Shiwu;
uint32_t HX711_Read(void)	
{
	unsigned long count; 
    unsigned char i; 
    IotGpioValue val = {1};
    IoTGpioSetOutputVal(IOT_GPIO_IDX_8, IOT_GPIO_VALUE1);
    hi_udelay(1);
    IoTGpioSetOutputVal(IOT_GPIO_OUTX_7, IOT_GPIO_VALUE0);
    count=0;
    while (val){
        IoTGpioGetInputVal(IOT_GPIO_IDX_8, &val);
    };
    for(i=0;i<24;i++)
        {
            IoTGpioSetOutputVal(IOT_GPIO_OUTX_7, IOT_GPIO_VALUE1);
            count=count<<1; 
            hi_udelay(1);
            IoTGpioSetOutputVal(IOT_GPIO_OUTX_7, IOT_GPIO_VALUE0);
            IoTGpioGetInputVal(IOT_GPIO_IDX_8, &val);
            if(val)
                count++;
            hi_udelay(1);
        }
    IoTGpioSetOutputVal(IOT_GPIO_OUTX_7, IOT_GPIO_VALUE1);
    count=count^0x800000;
    hi_udelay(1);
    IoTGpioSetOutputVal(IOT_GPIO_OUTX_7, IOT_GPIO_VALUE0);
	return(count);
}

void hx711_init()
{
    IoTGpioInit(IOT_GPIO_OUTX_7);
    IoTGpioInit(IOT_GPIO_IDX_8);
    // 设置GPIO为输出方向
    IoTGpioSetDir(IOT_GPIO_OUTX_7, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_GPIO_IDX_8, IOT_GPIO_DIR_IN);
    IoTGpioSetOutputVal(IOT_GPIO_OUTX_7, IOT_GPIO_VALUE1);	
}

uint32_t weighr_value(unsigned long Weight_x,int flag_x)
{
    flag_y=flag_x;
    HX711_Buffer = HX711_Read();
    if(HX711_Buffer > Weight_x)			
    
    {
        Weight_Shiwu = HX711_Buffer;
        Weight_Shiwu = Weight_Shiwu - Weight_x;				
        Weight_Shiwu = (int32_t)((float)Weight_Shiwu/GapValue); 	
    }
    else{
        Weight_Shiwu= (int32_t)0;
    }				
    return Weight_Shiwu;
}