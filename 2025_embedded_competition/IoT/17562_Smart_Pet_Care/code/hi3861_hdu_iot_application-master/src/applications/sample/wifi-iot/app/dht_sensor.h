#ifndef __DHT_SENSOR_H__
#define __DHT_SENSOR_H__

typedef struct {
    float temperature;
    float humidity;
} DHT_Data;

void DHT_Init(void);
int DHT_Read(DHT_Data *data);

#endif
