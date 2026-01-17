#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include <unistd.h>
#include <securec.h>
#include "spi.h"
#include "pinctrl.h"
#include "gpio.h"
#include "i2c.h"
#include "soc_osal.h"
#include "MAX.h"

#define I2C_SLAVE2_ADDR 0x57
#define MAX_MASK_CONT (0x1 << 7)
#define DOUBLE 2


void MAX_Reset(void) {
    MAX_Write_Reg(REG_MODE_CONFIG,0x40);
}

uint32_t MAX_SendData(uint8_t *buffer, uint32_t size)
{
    uint16_t dev_addr = I2C_SLAVE2_ADDR;
    i2c_data_t data = {0};
    data.send_buf = buffer;
    data.send_len = size;
    uint32_t retval = uapi_i2c_master_write(CONFIG_MAX_I2C_MASTER_BUS_ID, dev_addr, &data);
    if (retval != 0) {
        printf("I2cWrite(%02X) failed, %0X!\n", data.send_buf[1], retval);
        return retval;
    }
    return 0;
}

uint32_t MAX_Write_Reg(uint8_t regAddr, uint8_t byte)
{
    uint8_t buffer[] = {regAddr, byte};
    return MAX_SendData(buffer, sizeof(buffer));
}


uint32_t MAX_ReadData(uint8_t *buffer, uint32_t size)
{
    uint16_t dev_addr = I2C_SLAVE2_ADDR;
    i2c_data_t data = {0};
    data.receive_buf = buffer;
    data.receive_len = size;
    
    // 先发送设备地址（写模式）以选择设备
    uint8_t dummy_buf[1] = {0};
    i2c_data_t dummy_data = {
        .send_buf = dummy_buf,
        .send_len = 1
    };
    uapi_i2c_master_write(CONFIG_MAX_I2C_MASTER_BUS_ID, dev_addr, &dummy_data);
    
    // 再接收数据（读模式）
    uint32_t retval = uapi_i2c_master_read(CONFIG_MAX_I2C_MASTER_BUS_ID, dev_addr, &data);
    if (retval != 0) {
        printf("I2cRead failed, error code: %0X!\n", retval);
        return retval;
    }
    return 0;
}

// 从指定寄存器读取一个字节数据
uint32_t MAX_Read_Reg(uint8_t regAddr, uint8_t *byte)
{
    uint8_t buffer[2] = {regAddr, 0};
    
    // 先发送寄存器地址
    uint32_t retval = MAX_SendData(buffer, 1);
    if (retval != 0) {
        return retval;
    }
    
    // 再读取数据
    retval = MAX_ReadData(buffer + 1, 1);
    if (retval == 0) {
        *byte = buffer[1];
    }
    return retval;
}

// 读取多个数据字节
uint32_t MAX_ReadBytes(uint8_t regAddr, uint8_t *buffer, uint32_t size)
{
    if (size == 0 || buffer == NULL) {
        return -1;
    }
    
    // 先发送寄存器地址
    uint8_t reg_buf[1] = {regAddr};
    uint32_t retval = MAX_SendData(reg_buf, 1);
    if (retval != 0) {
        return retval;
    }
    
    // 再读取数据
    return MAX_ReadData(buffer, size);
}

/**
 * \brief        从MAX30102的FIFO寄存器读取一组样本数据
 * \par          详细说明
 *               该函数通过已封装的I2C接口从MAX30102的FIFO寄存器读取红光和红外光样本，
 *               每个样本为18位数据，存储在3个字节中（D17-D16 D15-D8 D7-D0）
 *
 * \param[out]   *pun_red_led   - 存储红光LED读数的指针
 * \param[out]   *pun_ir_led    - 存储红外LED读数的指针
 *
 * \retval       true  - 读取成功
 * \retval       false - 读取失败
 */
bool MAX_Read_Fifo(uint32_t *pun_red_led, uint32_t *pun_ir_led)
{
    // 参数有效性检查
    if (pun_red_led == NULL || pun_ir_led == NULL) {
        printf("Error: NULL pointer argument in maxim_max30102_read_fifo\n");
        return false;
    }

    uint32_t un_temp = 0;
    uint8_t uch_temp = 0;
    *pun_red_led = 0;
    *pun_ir_led = 0;
    uint8_t ach_i2c_data[6] = {0};

    // 读取并清除状态寄存器
    if (MAX_Read_Reg(REG_INTR_STATUS_1, &uch_temp) != 0) {
        printf("Failed to read REG_INTR_STATUS_1\n");
        return false;
    }
    if (MAX_Read_Reg(REG_INTR_STATUS_2, &uch_temp) != 0) {
        printf("Failed to read REG_INTR_STATUS_2\n");
        return false;
    }

    // 发送FIFO数据寄存器地址（使用MAX_Write_Reg替代i2c.write）
    if (MAX_Write_Reg(REG_FIFO_DATA, 0) != 0) {
        printf("Failed to write REG_FIFO_DATA address\n");
        return false;
    }

    // 读取6字节FIFO数据（使用MAX_ReadData替代i2c.read）
    if (MAX_ReadData(ach_i2c_data, 6) != 0) {
        printf("I2C read from FIFO failed\n");
        return false;
    }

    // 解析红光LED数据（3字节，18位）
    un_temp = (uint8_t)ach_i2c_data[0];
    un_temp <<= 16;
    *pun_red_led += un_temp;
    
    un_temp = (uint8_t)ach_i2c_data[1];
    un_temp <<= 8;
    *pun_red_led += un_temp;
    
    un_temp = (uint8_t)ach_i2c_data[2];
    *pun_red_led += un_temp;
    
    // 解析红外LED数据（3字节，18位）
    un_temp = (uint8_t)ach_i2c_data[3];
    un_temp <<= 16;
    *pun_ir_led += un_temp;
    
    un_temp = (uint8_t)ach_i2c_data[4];
    un_temp <<= 8;
    *pun_ir_led += un_temp;
    
    un_temp = (uint8_t)ach_i2c_data[5];
    *pun_ir_led += un_temp;
    
    // 掩码处理：保留低18位（MAX30102数据有效位为D17-D0）
    *pun_red_led &= 0x03FFFF;
    *pun_ir_led &= 0x03FFFF;
    
    return true;
}


// Send data
/*void MAX_WriteData(uint8_t *buffer, uint32_t buff_size)
{
    uint8_t data[MAX_WIDTH * DOUBLE] = {0};
    for (uint32_t i = 0; i < buff_size; i++) {
        data[i * DOUBLE] = MAX_CTRL_DATA | MAX_MASK_CONT;
        data[i * DOUBLE + 1] = buffer[i];
    }
    data[(buff_size - 1) * DOUBLE] = MAX_CTRL_DATA;
    MAX_SendData(data, sizeof(data));
}*/

// Initialize the oled screen
void MAX_Init(void)
{
    // Reset MAX
    MAX_Reset();
    // Init MAX
    MAX_Write_Reg(REG_INTR_ENABLE_1,0xc0); // INTR setting
    MAX_Write_Reg(REG_INTR_ENABLE_2,0x00);

    MAX_Write_Reg(REG_FIFO_WR_PTR,0x00); //FIFO_WR_PTR[4:0]
 
    MAX_Write_Reg(REG_OVF_COUNTER,0x00); //OVF_COUNTER[4:0]

    MAX_Write_Reg(REG_FIFO_RD_PTR,0x00);  //FIFO_RD_PTR[4:0]
    
    MAX_Write_Reg(REG_FIFO_CONFIG,0x0f); //sample avg = 1, fifo rollover=false, fifo almost full = 17

    MAX_Write_Reg(REG_MODE_CONFIG,0x03);  //0x02 for Red only, 0x03 for SpO2 mode 0x07 multimode LED

    MAX_Write_Reg(REG_SPO2_CONFIG,0x27);  // SPO2_ADC range = 4096nA, SPO2 sample rate (100 Hz), LED pulseWidth (400uS)

  
  MAX_Write_Reg(REG_LED1_PA,0x24);//Choose value for ~ 7mA for LED1

  MAX_Write_Reg(REG_LED2_PA,0x24);   // Choose value for ~ 7mA for LED2

  MAX_Write_Reg(REG_PILOT_PA,0x7f);  // Choose value for ~ 25mA for Pilot LED

}

