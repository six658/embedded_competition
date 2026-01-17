#include "smoke_sensor.h"
#include "adc.h"
#include <stdio.h>
#include "common_def.h"

static uint16_t last_smoke_adc = 0;
#define SMOKE_ADC_CHANNEL 5 // 假设烟雾传感器接在ADC通道5


void smoke_sensor_init(void) {

    uapi_adc_init(ADC_CLOCK_500KHZ);
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);
}


uint16_t smoke_sensor_read(void) {
    return last_smoke_adc;
}

bool is_smoke_detected(void) {
    return get_last_smoke_adc() > SMOKE_FIRE_THRESHOLD;
}

uint16_t get_last_smoke_adc(void) {
    return last_smoke_adc;
}

void set_last_smoke_adc(uint16_t value) {
    last_smoke_adc = value;
}