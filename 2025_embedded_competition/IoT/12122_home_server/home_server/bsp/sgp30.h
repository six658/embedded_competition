#ifndef SGP30_H
#define SGP30_H

#include "cmsis_os2.h"

#define SGP30_I2C_ADDR 0x58    // 器件的I2C从机地址
#define SGP30_I2C_IDX 1        // 模块的I2C总线号
#define SGP30_I2C_SPEED 50000 // 100KHz
#define I2C_MASTER_ADDR 0x0
/* io*/
#define I2C_SCL_MASTER_PIN 16
#define I2C_SDA_MASTER_PIN 15
#define CONFIG_PIN_MODE 2
/* 函数声明 */
uint32_t SGP30_ReadData(uint16_t *co2, uint16_t *tvoc);
uint32_t SGP30_WriteByteData(uint8_t byte1, uint8_t byte2);
/**
 * @brief   SGP30 初始化
 */
void SGP30_Init(void);

#endif
