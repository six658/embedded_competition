#ifndef SGP30_H
#define SGP30_H

#include <stdint.h>
static uint32_t SGP_Read(uint32_t* buffer, uint32_t buffLen);
static uint32_t SGP_Write(uint32_t* buffer, uint32_t buffLen);
uint32_t SGP_init();
uint32_t SGP_StartMeasure(void);
void SGP_DetMeasureResult(uint32_t* CO2);
void SGP_DetMeasureResult_B(uint32_t* CO2);
static uint32_t SGP_Write_B(uint32_t* buffer, uint32_t buffLen);
static uint32_t SGP_Write(uint32_t* buffer, uint32_t buffLen);
#endif
