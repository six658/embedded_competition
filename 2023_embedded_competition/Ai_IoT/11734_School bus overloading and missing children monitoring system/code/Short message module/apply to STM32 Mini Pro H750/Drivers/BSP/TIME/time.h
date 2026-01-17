#ifndef __TIME_H
#define __TIME_H

#include "./SYSTEM/sys/sys.h"
#define BTIM_TIM5_INT                       TIM5
#define BTIM_TIM5_INT_IRQn                  TIM5_IRQn
#define BTIM_TIM5_INT_IRQHandler            TIM5_IRQHandler
#define BTIM_TIM5_INT_CLK_ENABLE()          do{ __HAL_RCC_TIM5_CLK_ENABLE(); }while(0)  /* TIM5  ±÷” πƒ‹ */

void btim_tim5_int_init(uint16_t arr, uint16_t psc);

#endif
