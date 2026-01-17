#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_errno.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_i2c.h"
#include "iot_i2c_ex.h"

#define PCA_Addr 0x80
#define PCA_Model 0x00
#define LED0_ON_L 0x06
#define LED0_ON_H 0x07
#define LED0_OFF_L 0x08
#define LED0_OFF_H 0x09
#define PCA_Pre 0xFE

void PCA9685_Init(float hz,uint8_t angle);

void PCA9685_Write(uint8_t addr,uint8_t data);

uint8_t PCA9685_Read(uint8_t addr);

void PCA9685_setPWM(uint8_t num,uint16_t on,uint16_t off);

void PCA9685_setFreq(float freq);

void setAngle(uint8_t num,uint8_t angle);