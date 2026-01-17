#include "flame_sensor.h"
#include "adc.h" // 你的ADC驱动头文件
#include <stdio.h>
#include "common_def.h"

static uint16_t last_flame_adc = 0;
#define FLAME_ADC_CHANNEL 2 // 对应IO9


void flame_sensor_init(void) {

    uapi_adc_init(ADC_CLOCK_500KHZ);
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);
}


uint16_t flame_sensor_read(void) {
    return last_flame_adc;
}

bool is_fire_detected(void) {
    return get_last_flame_adc() > FLAME_FIRE_THRESHOLD;
}

uint16_t get_last_flame_adc(void) {
    return last_flame_adc;
}

void set_last_flame_adc(uint16_t value) {
    last_flame_adc = value;
}
