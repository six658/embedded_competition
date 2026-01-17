#ifndef _VOC__H_
#define _VOC__H_

#include <stdint.h> // 确保有 stdint.h 头文件支持类型定义

void voc_init(void);
void get_voc_data(void);
uint16_t get_voc_value(void);
uint16_t get_formaldehyde_value(void);
uint16_t get_eco2_value(void);
float get_temperature_value(void);
float get_humidity_value(void);

#endif