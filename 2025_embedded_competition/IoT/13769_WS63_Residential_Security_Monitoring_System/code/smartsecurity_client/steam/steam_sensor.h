#ifndef STEAM_SENSOR_H
#define STEAM_SENSOR_H


#include "pinctrl.h"
#include "soc_osal.h"
#include "adc.h"
#include "adc_porting.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"

#define STEAM_DETECT_THRESHOLD  1000  // 阈值需实测调整

// 初始化水滴传感器ADC
void steam_sensor_init(void);

// 采集一次水滴传感器ADC值
uint16_t steam_sensor_read(void);

// 判断是否检测到水滴
bool is_steam_detected(void);

// 获取最近一次采集的ADC值
uint16_t get_last_steam_adc(void);

void set_last_steam_adc(uint16_t value);

// extern adc_scan_config_t config;


#endif