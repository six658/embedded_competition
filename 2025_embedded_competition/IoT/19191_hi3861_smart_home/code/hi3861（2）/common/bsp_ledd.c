#include "bsp_ledd.h"


//LED初始化
void ledd_init(void)
{
    // 配置暖色引脚为GPIO输出
    hi_gpio_init();                                            // GPIO初始化
    hi_io_set_pull(WARM_PIN, HI_IO_PULL_DOWN);                  // 设置GPIO下拉
    hi_io_set_func(WARM_PIN, WARM_GPIO_FUN);                      // 设置IO为GPIO功能
    hi_gpio_set_dir(WARM_PIN, HI_GPIO_DIR_OUT);                 // 设置GPIO为输出模式

    // 配置白色引脚为GPIO输出
    // hi_gpio_init();                                            // GPIO初始化
    hi_io_set_pull(WHITE_PIN, HI_IO_PULL_DOWN);                  // 设置GPIO下拉
    hi_io_set_func(WHITE_PIN, WHITE_GPIO_FUN);                    // 设置IO为GPIO功能
    hi_gpio_set_dir(WHITE_PIN, HI_GPIO_DIR_OUT);                 // 设置GPIO为输出模式
}   