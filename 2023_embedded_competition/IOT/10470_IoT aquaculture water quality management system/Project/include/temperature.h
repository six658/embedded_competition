#ifndef TEMPERATURE_H
#define TEMPERATURE_H
extern float _temperature;
extern float WENDU_SET;
void temperature_test(void);
void DS18B20_IO_IN(void);
void DS18B20_IO_OUT(int _value);
void DS18B20_DQ_OUT(int _value);
int DS18B20_DQ_IN(void);
#endif