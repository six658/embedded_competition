#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "watchdog.h"
#include "app_init.h"
#include "../inc/button.h"
#include "../inc/command.h"

#define BUTTON_GPIO1 3
#define BUTTON_GPIO2 13
static int g_ledState1 = 0;
static int g_ledState2 = 0;

void Formation_1(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);
    g_ledState1 = !g_ledState1;
    printf("按键_1被按下**********进行编队1\r\n");
    FM1();
}
void Formation_2(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);
    g_ledState2 = !g_ledState2;
    printf("按键_2被按下_进行编队2\r\n");
    FM2();
}
void send_data_server(void)
{
    uapi_pin_set_mode(BUTTON_GPIO1, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(BUTTON_GPIO1, PIN_PULL_TYPE_UP);    
    uapi_gpio_set_dir(BUTTON_GPIO1, GPIO_DIRECTION_INPUT);
 
    uapi_pin_set_mode(BUTTON_GPIO2, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(BUTTON_GPIO2, PIN_PULL_TYPE_UP); 
    uapi_gpio_set_dir(BUTTON_GPIO2, GPIO_DIRECTION_INPUT);
    uapi_gpio_register_isr_func(BUTTON_GPIO1, GPIO_INTERRUPT_FALLING_EDGE, Formation_1);
    uapi_gpio_register_isr_func(BUTTON_GPIO2, GPIO_INTERRUPT_FALLING_EDGE, Formation_2);

    uapi_watchdog_kick();
}
