#ifndef __FONT_H
#define __FONT_H 	   

#include "osal_debug.h"
#include "osal_task.h"
#include "cmsis_os2.h"
extern const uint8_t  asc2_1206[95][12];
extern const uint8_t  asc2_1608[95][16];
extern const uint8_t  asc2_2412[95][48];
//extern const uint8_t  asc2_3216[95][64];

extern const uint8_t gImage_clock[1152];
extern const uint8_t gImage_sleep[1152];
extern const uint8_t gImage_open[153600];
extern const uint8_t gImage_white[153600];
// extern const uint8_t gImage_line[153600];
// extern const uint8_t gImage_charge[153600];
// extern const uint8_t gImage_battery0[153600];
// extern const uint8_t gImage_battery1[153600];
// extern const uint8_t gImage_battery2[153600];
// extern const uint8_t gImage_battery3[153600];
// extern const uint8_t gImage_battery4[153600];
// extern const uint8_t gImage_battery5[153600];
#endif
