#ifndef SK9822_INTERFACE_H
#define SK9822_INTERFACE_H

#include <stdint.h>

// 初始化 SK9822 灯带
void sk9822_init(void);

// 设置 SK9822 灯带亮度的函数
void sk9822_set_brightness(uint8_t brightness);

#endif // SK9822_INTERFACE_H