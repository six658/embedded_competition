#include "../inc/shake.h"

void shake_start(void)
{
    uapi_pin_set_mode(4, 2);
    uapi_gpio_set_dir(4, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(4, GPIO_LEVEL_HIGH);
    osal_msleep(300);
    uapi_gpio_set_val(4, GPIO_LEVEL_LOW);
    osal_msleep(300);
    uapi_gpio_set_val(4, GPIO_LEVEL_HIGH);
    osal_msleep(300);
    uapi_gpio_set_val(4, GPIO_LEVEL_LOW);
}

void shake_off(void)
{
    uapi_pin_set_mode(4, 2);
    uapi_gpio_set_dir(4, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(4, GPIO_LEVEL_HIGH);
    osal_msleep(1000);
    uapi_gpio_set_val(4, GPIO_LEVEL_LOW);
}