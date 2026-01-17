#ifndef __HAL_BSP_SHT20_H__
#define __HAL_BSP_SHT20_H__

#include "cmsis_os2.h"

#define SHT20_I2C_ADDR 0x40 
#define SHT20_I2C_IDX 1 
#define SHT20_I2C_SPEED 100000 

#define SHT20_HoldMaster_Temp_REG_ADDR 0xE3 
#define SHT20_HoldMaster_Humi_REG_ADDR 0xE5
#define SHT20_NoHoldMaster_Temp_REG_ADDR 0xF3
#define SHT20_NoHoldMaster_Humi_REG_ADDR 0xF5
#define SHT20_W_USER_REG_ADDR 0xE6
#define SHT20_R_USER_REG_ADDR 0xE7
#define SHT20_SW_REG_ADDR 0xFE

void SHT20_ReadData(float *temp, float *humi);
void SHT20_Init(void);

#endif