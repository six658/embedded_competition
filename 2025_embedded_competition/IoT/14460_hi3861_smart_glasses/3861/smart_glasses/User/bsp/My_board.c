/*
 * @Author:
 * @Date: 2025-05-04 17:05:44
 * @brief: 一些主板定义
 * @LastEditTime: 2025-07-10 09:54:49
 * @FilePath: \hi3861\src\vendor\smart_glasses_project\smart_glasses\User\bsp\My_board.c
 */

#include "My_board.h"

void delay_ms(int ms)
{
    usleep(ms * 1000);
}

void delay_us(int us)
{
    usleep(us);
}

void delay_s(int s)
{
    usleep(s*1000000);
}