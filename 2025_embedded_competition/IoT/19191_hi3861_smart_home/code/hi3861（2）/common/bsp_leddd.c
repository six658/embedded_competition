#include "bsp_leddd.h"


//LED初始化
void leddd_init(void)
{
    // 配置暖色引脚为GPIO输出
    hi_gpio_init();                                            // GPIO初始化
    hi_io_set_pull(WAR_PIN, HI_IO_PULL_DOWN);                  // 设置GPIO下拉
    hi_io_set_func(WAR_PIN, WAR_GPIO_FUN);                      // 设置IO为GPIO功能
    hi_gpio_set_dir(WAR_PIN, HI_GPIO_DIR_OUT);                 // 设置GPIO为输出模式

    // 配置白色引脚为GPIO输出
    // hi_gpio_init();                                            // GPIO初始化
    hi_io_set_pull(WHIT_PIN, HI_IO_PULL_DOWN);                  // 设置GPIO下拉
    hi_io_set_func(WHIT_PIN, WHIT_GPIO_FUN);                    // 设置IO为GPIO功能
    hi_gpio_set_dir(WHIT_PIN, HI_GPIO_DIR_OUT);                 // 设置GPIO为输出模式
}   