#ifndef FLAME_SENSOR_H
#define FLAME_SENSOR_H

#include <stdbool.h>
#include <stdint.h>

#define FLAME_FIRE_THRESHOLD  2000          // 阈值需实测调整

// 初始化火焰传感器ADC
void flame_sensor_init(void);

// 采集一次火焰传感器ADC值
uint16_t flame_sensor_read(void);

// 判断是否发生火灾
bool is_fire_detected(void);

// 获取最近一次采集的ADC值
uint16_t get_last_flame_adc(void);

// 新增
void set_last_flame_adc(uint16_t value);

// 关闭火焰传感器

#endif