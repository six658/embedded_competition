#ifndef _TB_H_
#define _TB_H_

#include <stdint.h>
#include "errcode.h"


#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

uint16_t adc_get_single_value(void);
float ts_get_tb(void);
void print_tb(float temp);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif
#endif