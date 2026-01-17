#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "systick.h"
#include "i2c.h"
#include "osal_debug.h"
#include "../common/ssd1306_fonts.h"
#include "../common/ssd1306.h"
#include "watchdog.h"
#include "app_init.h"

#define DELAY_US20 20
#define DELAY_10MS 10

/* 新增宏定义 - 超声波引脚配置 */

#define TRIG_LEFT  0  // 左侧触发引脚
#define ECHO_LEFT  1  // 左侧回波引脚
#define TRIG_MID   2  // 原BSP_LED_0 (中间触发)
#define ECHO_MID   3  // 原BSP_LED_1 (中间回波)
#define TRIG_RIGHT 4  // 右侧触发引脚
#define ECHO_RIGHT 5  // 右侧回波引脚

/* 超声波测量结构体 */
typedef struct {
    float left;
    float middle;
    float right;
} DistanceData_t;

void Hcsr04Init(void) {

    // 初始化左侧模块
    uapi_pin_set_mode(TRIG_LEFT, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(TRIG_LEFT, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(TRIG_LEFT, GPIO_LEVEL_LOW);
    
    uapi_pin_set_mode(ECHO_LEFT, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(ECHO_LEFT, GPIO_DIRECTION_INPUT);

    // 初始化中间模块
    uapi_pin_set_mode(TRIG_MID, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(TRIG_MID, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(TRIG_MID, GPIO_LEVEL_LOW);
    
    uapi_pin_set_mode(ECHO_MID, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(ECHO_MID, GPIO_DIRECTION_INPUT);

    // 初始化右侧模块
    uapi_pin_set_mode(TRIG_RIGHT, 2);
    uapi_gpio_set_dir(TRIG_RIGHT, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(TRIG_RIGHT, GPIO_LEVEL_LOW);
    
    uapi_pin_set_mode(ECHO_RIGHT, 4);
    uapi_gpio_set_dir(ECHO_RIGHT, GPIO_DIRECTION_INPUT);
}

/* 单模块距离测量函数 (内部使用) */
static float MeasureSingleDistance(uint8_t trig_pin, uint8_t echo_pin) {
    uint64_t start_time = 0, time = 0;
    unsigned int flag = 0;
    gpio_level_t value;

    // 发送20us触发脉冲
    uapi_gpio_set_val(trig_pin, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(DELAY_US20);
    uapi_gpio_set_val(trig_pin, GPIO_LEVEL_LOW);

    // 检测回波信号
    while (1) {
        value = uapi_gpio_get_output_val(echo_pin);
        
        if (value == GPIO_LEVEL_HIGH && flag == 0) {
            start_time = uapi_systick_get_us();
            flag = 1;
        }
        
        if (value == GPIO_LEVEL_LOW && flag == 1) {
            time = uapi_systick_get_us() - start_time;
            break;
        }
    }
    return time * 0.017;  // 340m/s / 2 = 0.017cm/us
}

/* 三方向距离测量函数 */
DistanceData_t GetDistances(void) {
    DistanceData_t dist;
    // char display_buf[32] = {0};

    // 依次测量三个方向
    dist.left   = MeasureSingleDistance(TRIG_LEFT, ECHO_LEFT);
    dist.middle = MeasureSingleDistance(TRIG_MID, ECHO_MID);
    dist.right  = MeasureSingleDistance(TRIG_RIGHT, ECHO_RIGHT);



    return dist;
}