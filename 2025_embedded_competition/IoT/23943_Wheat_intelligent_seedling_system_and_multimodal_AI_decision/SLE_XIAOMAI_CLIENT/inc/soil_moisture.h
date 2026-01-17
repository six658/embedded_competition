#ifndef SOIL_MOISTURE_H
#define SOIL_MOISTURE_H

#include "pinctrl.h"
#include "soc_osal.h"
#include "adc.h"
#include "adc_porting.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"

// 定义一个宏，用于传感器的ADC通道
#define Q_SENSOR_CHAN_NAME 0
// 空气中读数，对应土壤湿度0%
#define AIR_READING -1790
// 水中读数，对应土壤湿度100%
#define WATER_READING -3080

#define ADC_AUTO_SAMPLE_TEST_TIMES        1500  

// 数据结构定义
typedef struct {
    float SoilMoisture; // 土壤湿度
} SoilMoistureData;

void test_adc_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next);
void adc_task(void);
void adc_init(void);

#endif