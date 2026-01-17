

#ifndef __PCA9555_H
#define __PCA9555_H



#define PCA9555_ADDRESS 0x20    //地址格式： 0100 A2 A1 A0 R/!W

#define PCA9555_READ_ADDR     (0X41)
#define PCA9555_WRITE_ADDR    (0X40)
#define WRITELEN  2

/* 定义PAC9555的寄存器地址 */
#define	PCA9555_REG_OUT0    0x02 // 输出寄存器0地址
#define	PCA9555_REG_OUT1    0x03 // 输出寄存器1地址
#define	PCA9555_REG_CFG0    0x06 // 方向配置寄存器0地址
#define	PCA9555_REG_CFG1    0x07 // 方向配置寄存器1地址

#define PCA5555_I2C_IDX 0
#define IOT_I2C_IDX_BAUDRATE         400000 // 400k

uint32_t PCA_WriteReg(uint8_t reg_addr, uint8_t reg_val);
void InitPCA9555(void);

#endif 