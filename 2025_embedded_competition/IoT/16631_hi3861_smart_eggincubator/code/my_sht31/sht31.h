#include "iot_gpio.h"
#include "iot_gpio_ex.h"

#define SHT31_DEFAULT_ADDR         (uint8_t)(0x44<<1) //SHT31的I2C从机地址
// 单次测量
#define SHT31_MEAS_HIGHREP_STRETCH 0x2C06 
#define SHT31_MEAS_MEDREP_STRETCH  0x2C0D 
#define SHT31_MEAS_LOWREP_STRETCH  0x2C10 
#define SHT31_MEAS_HIGHREP         0x2400 
#define SHT31_MEAS_MEDREP          0x240B
#define SHT31_MEAS_LOWREP          0x2416
// 自带加热器（默认关闭）
#define SHT31_READSTATUS           0xF32D
#define SHT31_CLEARSTATUS          0x3041
#define SHT31_SOFTRESET            0x30A2
#define SHT31_HEATER_ENABLE        0x306D
#define SHT31_HEATER_DISABLE       0x3066
//CRC校验
#define CRC8_POLYNOMIAL 0x31  // 多项式: x^8 + x^5 + x^4 + 1
#define CRC8_INIT_VALUE 0xFF  // 初始化值为0xFF
#define CRC8_XOR_OUT 0x00    // 最终异或值为0x00

#define IOT_I2C_IDX_BAUDRATE (100 * 1000) //波特率设置100k
#define SHT31_I2C_IDX 0 //I2C0

#ifndef SHT31_H_
#define SHT31_H_
void SHT31_Init();
void SHT31_ReadTempHumi(double *temperature,double *humidity,uint16_t measure_cmd);
#endif