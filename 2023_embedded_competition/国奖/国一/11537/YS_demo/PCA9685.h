

#ifndef __PCA9685_H
#define __PCA9685_H


#define PCA5555_I2C_IDX 0
#define IOT_I2C_IDX_BAUDRATE         400000 // 400k

#define PCA9685_ADDRESS 0x80
#define PCA9685_WRITE_ADDR 0x80
#define PCA_Addr 0x80
#define PCA_Model 0x00
#define LED0_ON_L 0x06
#define LED0_ON_H 0x07
#define LED0_OFF_L 0x08
#define LED0_OFF_H 0x09
#define PCA_Pre 0xFE

#define Servo_MAX   365
#define Servo_MIN   265

void PCA9685_Write(uint8_t addr,uint8_t data);
void PCA9685_setPWM(uint8_t num,uint32_t on,uint32_t off);
void InitPCA9685(void);


#endif 