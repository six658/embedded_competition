#ifndef AHT10_H
#define AHT10_H

#include <stdint.h>

uint32_t AHT10_Calibrate(void);

uint32_t AHT10_StartMeasure(void);

uint32_t AHT10_GetMeasureResult(float* temp1, float* humi1);

#endif  // AHT10_H
