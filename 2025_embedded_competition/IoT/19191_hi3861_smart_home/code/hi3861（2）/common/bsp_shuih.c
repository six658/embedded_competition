#include "bsp_shuih.h"


//LED初始化
void shuih_init(void)
{
    hi_gpio_init();                                            // GPIO初始化
    hi_io_set_pull(SHUIH_PIN, HI_IO_PULL_DOWN);                  // 设置GPIO下拉
    hi_io_set_func(SHUIH_PIN, SHUIH_GPIO_FUN);                      // 设置IO为GPIO功能
    hi_gpio_set_dir(SHUIH_PIN, HI_GPIO_DIR_OUT);                 // 设置GPIO为输出模式
}