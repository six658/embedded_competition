#ifndef __MQ2_H
#define __MQ2_H

#include <stdbool.h>
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;

typedef signed char int8_t;
typedef signed short int16_t;
typedef signed int int32_t;

float Smog_Get_Vol(void);
float Smog_GetPPM(void);
void MQ2_Task(void);

extern _Bool co_flag;     // co超标标志位

#endif
