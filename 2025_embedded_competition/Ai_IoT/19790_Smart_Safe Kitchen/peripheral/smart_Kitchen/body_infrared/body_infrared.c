#include "body_infrared.h"
#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "test_suite_log.h"
#include "app_init.h"


float light_sensor_value=0;


/*
BLUE ==> GPIO10
GREEN  ==> GPIO11
RED    ==> GPIO07
*/
void led_init(void)
{
    uapi_pin_set_mode(GPIO_10, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(GPIO_11, HAL_PIO_FUNC_GPIO);
    //uapi_pin_set_mode(GPIO_07, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(GPIO_10, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(GPIO_11, GPIO_DIRECTION_OUTPUT);
    //uapi_gpio_set_dir(GPIO_07, GPIO_DIRECTION_OUTPUT);
}

void led_ctrl(int led_color, int led_state)
{
    switch(led_color)
    {
    case LED_COLOR_RED:
        uapi_gpio_set_val(GPIO_07, (gpio_level_t) led_state);
        break;
    case LED_COLOR_BLUE:
        uapi_gpio_set_val(GPIO_10, (gpio_level_t) led_state);
        break;
    case LED_COLOR_GREEN:
        uapi_gpio_set_val(GPIO_11, (gpio_level_t) led_state);
        break;
    }
}



/*
REL ==> GPIO12
*/
void body_infrared_init(void)
{
    uapi_pin_set_mode(GPIO_12, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(GPIO_12, GPIO_DIRECTION_INPUT);
}

int body_infrared_get_value(void)
{
    return uapi_gpio_get_val(GPIO_12);
}

