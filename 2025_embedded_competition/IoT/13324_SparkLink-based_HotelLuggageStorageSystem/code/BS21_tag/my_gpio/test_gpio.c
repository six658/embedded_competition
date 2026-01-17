#include "test_gpio.h"


#define BUTTON_PIN 22
void gpio_init()
{
    uapi_pin_set_mode(BLINKY_PIN, HAL_PIO_FUNC_GPIO);

    uapi_gpio_set_dir(BLINKY_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BLINKY_PIN, GPIO_LEVEL_HIGH);

}



void gpio_callback_func(void)
{
    hal_reboot_chip();
}
void button_reboot()
{
    uapi_pin_set_mode(BUTTON_PIN, HAL_PIO_FUNC_GPIO);    //设置引脚复用模式为GPIO
    uapi_pin_set_pull(BUTTON_PIN, PIN_PULL_UP);     //设置GPIO为上拉模式
    uapi_gpio_set_dir(BUTTON_PIN, GPIO_DIRECTION_INPUT); //设置GPIO方向为输入方向
    uapi_gpio_register_isr_func(BUTTON_PIN, GPIO_INTERRUPT_DEDGE, gpio_callback_func);//注册GPIO中断回调  
}