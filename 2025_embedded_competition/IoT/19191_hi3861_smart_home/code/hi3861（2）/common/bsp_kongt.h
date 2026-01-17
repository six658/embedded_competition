#ifndef BSP_KONGT_H
#define BSP_KONGT_H

#include "cmsis_os2.h"
#include "hi_io.h"
#include "hi_gpio.h"

//管脚定义
#define KONGT_PIN         HI_IO_NAME_GPIO_0
#define KONGT_GPIO_FUN    HI_IO_FUNC_GPIO_0_GPIO

#define KONGT(a)          hi_gpio_set_ouput_val(KONGT_PIN,a)

//函数声明
void kongt_init(void);

#endif