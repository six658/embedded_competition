#ifndef BEEP_H
#define BEEP_H

#include "cmsis_os2.h"
#include "hi_io.h"
#include "hi_gpio.h"

//管脚定义
#define BEEP_PIN         HI_IO_NAME_GPIO_9
#define BEEP_GPIO_FUN    HI_IO_FUNC_GPIO_9_GPIO

#define BEEP(a)          hi_gpio_set_ouput_val(BEEP_PIN,a)

//函数声明
void beep_init(void);
void beep_alarm(uint16_t cnt,uint16_t time);

#endif

