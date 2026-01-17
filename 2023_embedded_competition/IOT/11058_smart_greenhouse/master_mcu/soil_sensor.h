#ifndef __SOIL_SENSOR_H
#define __SOIL_SENSOR_H
#include <unistd.h>
void Uart1Init(uint16_t rate);
void Uart2Init(uint16_t rate);
void UartTask_ph(uint16_t *ph_num,uint16_t *average_ph);
void UartTask_tem_humid(uint16_t *humides,uint16_t *atomes,uint16_t *average_humides,uint16_t *average_atomes);
void screen_read(uint16_t Tem,uint16_t Hum,uint16_t co2,uint16_t Light,uint16_t atomes,uint16_t ph_num,uint16_t humides);


#endif