#include "steam_sensor.h"
#include "adc.h"
#include <stdio.h>
#include "common_def.h"

static uint16_t last_steam_adc = 0; // 保存最近一次的ADC值
#define STEAM_ADC_CHANNEL 4 // 对应GPIO11,gpio10为蜂鸣器接口


void steam_sensor_init(void) {
    uapi_adc_init(ADC_CLOCK_500KHZ);
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);
}

uint16_t steam_sensor_read(void) {
    return last_steam_adc; // 直接返回回调更新的值

}

bool is_steam_detected(void) {
    return get_last_steam_adc() > STEAM_DETECT_THRESHOLD;
}

uint16_t get_last_steam_adc(void) {
    return last_steam_adc;
}

void set_last_steam_adc(uint16_t value) {
    last_steam_adc = value;
}