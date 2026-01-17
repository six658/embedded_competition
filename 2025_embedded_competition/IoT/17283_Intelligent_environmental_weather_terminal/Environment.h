#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H
#include <stdint.h>
uint32_t AHT20_Calibrate(void);
uint32_t AHT20_StartMeasure(void);
uint32_t AHT20_GetMeasureResult(float* temp,float* humi);
#endif