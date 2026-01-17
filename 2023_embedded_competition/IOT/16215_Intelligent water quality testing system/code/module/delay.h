#ifndef __DELAY_H__
#define __DELAY_H__

#include <stm32f10x.h>

extern uint8_t fac_us;
extern uint16_t fac_ms;

void delay_init(uint8_t SYSCLK);
void delay_us(uint32_t nus);
void delay_ms(uint32_t nms);
#endif
