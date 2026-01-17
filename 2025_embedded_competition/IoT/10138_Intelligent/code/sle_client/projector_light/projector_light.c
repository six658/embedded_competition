#include "projector_light.h"
#include "pinctrl.h"
#include "gpio.h"
#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "platform_core_rom.h"



void Light_Init(void)
{
    uapi_pin_set_mode(GPIO_05, PIN_MODE_4);
    
    // 配置GPIO为输出模式 低电平
    uapi_gpio_set_dir(GPIO_05, GPIO_DIRECTION_OUTPUT);

    
    
    // 配置GPIO为输出模式 
    uapi_gpio_set_dir(GPIO_05, GPIO_DIRECTION_OUTPUT);
}


//sos亮起
void SOS_Light(void)
{
    
    uapi_gpio_set_val(GPIO_05, GPIO_LEVEL_HIGH);

}




void close_SOS_Light(void)
{
    uapi_gpio_set_val(GPIO_05, GPIO_LEVEL_LOW);
}