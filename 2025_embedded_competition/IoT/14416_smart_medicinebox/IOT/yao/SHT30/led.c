// led.c
#include "led.h"
#include "pinctrl.h"
#include "soc_osal.h"
#include "gpio.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"

#include "tcxo.h"
// LED控制引脚（根据实际硬件定义）
#define LED_PIN 0  // 你的LED连接的引脚号

// 初始化LED（设置引脚模式为输出，初始关闭）
void led_init(void) {
    // 设置引脚模式为GPIO
    uapi_pin_set_mode(LED_PIN, PIN_MODE_0);
    // 设置为输出方向
    uapi_gpio_set_dir(LED_PIN, GPIO_DIRECTION_OUTPUT);
    // 初始状态：关闭LED（低电平，根据硬件极性调整）
    uapi_gpio_set_val(LED_PIN, GPIO_LEVEL_LOW);
}

// 打开LED（输出高电平，根据硬件极性调整）
void led_on(void) {
    uapi_gpio_set_val(LED_PIN, GPIO_LEVEL_HIGH);
}

// 关闭LED（输出低电平，根据硬件极性调整）
void led_off(void) {
    uapi_gpio_set_val(LED_PIN, GPIO_LEVEL_LOW);
}