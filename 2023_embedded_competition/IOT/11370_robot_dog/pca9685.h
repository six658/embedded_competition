#ifndef PCA9685_H__
#define PCA9685_H__

#include <stdint.h>


void PCA9685_Init(float hz,uint8_t angle);


 void PCA9685_setPWM(uint8_t channel, uint16_t on, uint16_t off);

void PCA9685_setFreq(float freq);

void setAngle(uint8_t num,uint8_t angle);

#endif /* PCA9685_H__ */