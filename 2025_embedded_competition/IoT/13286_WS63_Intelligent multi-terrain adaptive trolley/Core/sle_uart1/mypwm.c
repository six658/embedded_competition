#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include "gpio.h"
#include <pinctrl_porting.h>
#include "common_def.h"
#include "soc_osal.h"
#include "timer.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "tcxo.h"
#include "chip_core_irq.h"
#include "pinctrl.h"
#include "stdbool.h"
#include "gpio.h"
/**
 * 生成50Hz特定占空比的PWM波
 * @param pinNum 引脚编号
 * @param dutyCycle 占空比(0.0-1.0)
 * @param durationMs PWM输出持续时间(毫秒)
 */
void pwm_init(void)
{
    uapi_pin_set_mode(2, HAL_PIO_FUNC_GPIO);    //设置引脚复用模式为GPIO
    uapi_gpio_set_dir(2, GPIO_DIRECTION_OUTPUT);//设置GPIO方向为输出方向
}
void generatePwm(uint8_t pinNum, float dutyCycle, uint32_t durationMs) {
    // 50Hz PWM的周期为20ms (20,000微秒)
    const uint32_t periodUs = 20000;
    // 高电平时间
    uint32_t highTimeUs = (uint32_t)(periodUs * dutyCycle);
    // 低电平时间
    uint32_t lowTimeUs = periodUs - highTimeUs;
    // 计算需要输出的周期数
    uint32_t cycles = durationMs * 50 / 1000;

    // 输出PWM波
    for (uint32_t i = 0; i < cycles; i++) {
        // 高电平
        uapi_gpio_set_val(pinNum, true);
        uint32_t startTime = uapi_tcxo_get_us();
        while (uapi_tcxo_get_us() - startTime < highTimeUs);

        // 低电平
        uapi_gpio_set_val(pinNum, false);
        startTime = uapi_tcxo_get_us();
        while (uapi_tcxo_get_us() - startTime < lowTimeUs);
    }
} 