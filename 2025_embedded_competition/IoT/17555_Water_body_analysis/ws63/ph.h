#ifndef _PH_H_
#define _PH_H_

#include <stdint.h>
#include "errcode.h"


#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

uint16_t adc_get_single_value(void);
float ph_get(void);
void print_ph(float temp);  // 新增函数声明

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif
#endif