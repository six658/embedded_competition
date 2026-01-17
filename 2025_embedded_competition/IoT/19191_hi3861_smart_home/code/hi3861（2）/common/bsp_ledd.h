#ifndef BSP_LEDD_H
#define BSP_LEDD_H

#include "cmsis_os2.h"
#include "hi_io.h"
#include "hi_gpio.h"

//管脚定义
#define WARM_PIN         HI_IO_NAME_GPIO_5
#define WARM_GPIO_FUN    HI_IO_FUNC_GPIO_5_GPIO

#define WHITE_PIN         HI_IO_NAME_GPIO_6
#define WHITE_GPIO_FUN    HI_IO_FUNC_GPIO_6_GPIO

// 输出控制宏（0=低电平，1=高电平）
#define SET_WARM(a)  hi_gpio_set_ouput_val(WARM_PIN, a)   // 控制暖色负极
#define SET_WHITE(b) hi_gpio_set_ouput_val(WHITE_PIN, b)  // 控制白色负极



//函数声明
void ledd_init(void);


#endif