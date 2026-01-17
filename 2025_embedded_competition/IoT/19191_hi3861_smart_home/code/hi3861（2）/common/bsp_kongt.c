#include "bsp_kongt.h"


//LED初始化
void kongt_init(void)
{
    hi_gpio_init();                                            // GPIO初始化
    hi_io_set_pull(KONGT_PIN, HI_IO_PULL_DOWN);                  // 设置GPIO下拉
    hi_io_set_func(KONGT_PIN, KONGT_GPIO_FUN);                      // 设置IO为GPIO功能
    hi_gpio_set_dir(KONGT_PIN, HI_GPIO_DIR_OUT);                 // 设置GPIO为输出模式
}