#ifndef __HX711_H__
#define __HX711_H__

#include <stdint.h>

void hx711_init(void);
void hx711_get_maopi(void);
int32_t hx711_get_weight(void);
void HX711_HandleStart(void);
void HX711_HandleEnd(void);


#endif
