#include "projector_light.h"
#include "pinctrl.h"
#include "gpio.h"
#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "platform_core_rom.h"



void Light_Init(void)
{
    uapi_pin_set_mode(GPIO_10, HAL_PIO_FUNC_GPIO);
    
    // 配置GPIO为输出模式 低电平
    uapi_gpio_set_dir(GPIO_10, GPIO_DIRECTION_OUTPUT);

    uapi_pin_set_mode(GPIO_09, HAL_PIO_FUNC_GPIO);
    
    // 配置GPIO为输出模式 高电平
    uapi_gpio_set_dir(GPIO_09, GPIO_DIRECTION_OUTPUT);
}


//主动式迎宾灯亮起
void Welcome_Light(void)
{
    
    uapi_gpio_set_val(GPIO_10, GPIO_LEVEL_HIGH);

}



//保持车距灯亮起
void Keep_Distance(void)
{
    
    uapi_gpio_set_val(GPIO_09, GPIO_LEVEL_HIGH);

}

void close_Welcome_Light(void)
{
    uapi_gpio_set_val(GPIO_10, GPIO_LEVEL_LOW);
}

void close_Keep_Distance(void)
{
    uapi_gpio_set_val(GPIO_09, GPIO_LEVEL_LOW);
}