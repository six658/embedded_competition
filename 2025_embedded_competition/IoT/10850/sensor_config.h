/* sensor_config.h */
#ifndef __SENSOR_CONFIG_H__
#define __SENSOR_CONFIG_H__

// ADC参考电压和分辨率
#define VREF           3.3f    // 参考电压3.3V
#define ADC_RESOLUTION 4096.0f // 12位ADC

// 传感器数据范围限制
#define MAX_TDS_VALUE  2000.0f // TDS最大值(ppm)

#endif // __SENSOR_CONFIG_H__