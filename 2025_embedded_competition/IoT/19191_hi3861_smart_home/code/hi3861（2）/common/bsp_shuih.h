#ifndef BSP_SHUIH_H
#define BSP_SHUIH_H

#include "cmsis_os2.h"
#include "hi_io.h"
#include "hi_gpio.h"

//管脚定义
#define SHUIH_PIN         HI_IO_NAME_GPIO_1
#define SHUIH_GPIO_FUN    HI_IO_FUNC_GPIO_1_GPIO

#define SHUIH(a)          hi_gpio_set_ouput_val(SHUIH_PIN,a)

//函数声明
void kongt_init(void);

#endif