#ifndef __STH_H
#define __STH_H

#include <stdint.h>
void STH_GetData(uint32_t* Tem,uint32_t* Hum,uint32_t* Tem_B,uint32_t* Hum_B);
uint32_t STH_Start();
static uint32_t STH_Write(uint32_t* buffer, uint32_t buffLen);
static uint32_t STH_Read(uint32_t* buffer, uint32_t buffLen);
static uint32_t STH_Write_B(uint32_t* buffer, uint32_t buffLen);
static uint32_t STH_Read_B(uint32_t* buffer, uint32_t buffLen);

#endif
