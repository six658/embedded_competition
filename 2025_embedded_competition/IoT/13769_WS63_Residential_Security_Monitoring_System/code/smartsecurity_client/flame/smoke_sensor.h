#ifndef SMOKE_SENSOR_H
#define SMOKE_SENSOR_H

#include <stdbool.h>
#include <stdint.h>

#define SMOKE_FIRE_THRESHOLD  1000 // 阈值需实测调整

// 初始化烟雾传感器ADC
void smoke_sensor_init(void);

// 采集一次烟雾传感器ADC值
uint16_t smoke_sensor_read(void);

// 判断是否发生烟雾火灾
bool is_smoke_detected(void);

// 获取最近一次采集的ADC值
uint16_t get_last_smoke_adc(void);

// 设置最近一次采集的ADC值（供回调使用）
void set_last_smoke_adc(uint16_t value);

#endif
