#ifndef __GY20_H
#define __GY20_H

#include <stdint.h>
static uint32_t GY_Read(uint32_t* buffer, uint32_t buffLen);
static uint32_t GY_Write(uint32_t* buffer, uint32_t buffLen);
static uint32_t GY_Write_VCC(uint32_t* buffer, uint32_t buffLen);
static uint32_t GY_Read_VCC(uint32_t* buffer, uint32_t buffLen);
uint32_t GY20_Init();
uint32_t GY_StartMeasure();
void GY_GetData(uint32_t *Light);

#endif
