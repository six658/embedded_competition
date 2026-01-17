#ifndef __ROBOT_L9110S_H__
#define __ROBOT_L9110S_H__

#include "iot_gpio.h" // 因为用到了 IotGpioValue


// 函数声明
void gpio_control(unsigned int gpio, IotGpioValue value);
void car_backward(void);
void car_forward(void);
void car_left(void);
void car_right(void);
void car_stop(void);
void car_spin_left(void); // <--- 新增的函数声明
#endif // __ROBOT_L9110S_H__