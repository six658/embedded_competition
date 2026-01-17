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

// 发送起始信号
void i2c_start(void) {
    uapi_gpio_set_val(GPIO_12, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO_10, GPIO_LEVEL_HIGH);
    osal_udelay(2);

    uapi_gpio_set_val(GPIO_12, GPIO_LEVEL_LOW);
    osal_udelay(2);

    uapi_gpio_set_val(GPIO_10, GPIO_LEVEL_LOW);
    osal_udelay(2);
}

// 发送停止信号
void i2c_stop(void) {
    uapi_gpio_set_dir(GPIO_12, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(GPIO_10, GPIO_DIRECTION_OUTPUT);

    uapi_gpio_set_val(GPIO_10, GPIO_LEVEL_LOW);
    osal_udelay(2);

    uapi_gpio_set_val(GPIO_12, GPIO_LEVEL_LOW);
    osal_udelay(2);

    uapi_gpio_set_val(GPIO_10, GPIO_LEVEL_HIGH);
    osal_udelay(2);

    uapi_gpio_set_val(GPIO_12, GPIO_LEVEL_HIGH);
    osal_udelay(2);
}

// 发送一个字节
uint8_t i2c_send_byte(uint8_t byte) {
    uapi_gpio_set_dir(GPIO_12, GPIO_DIRECTION_OUTPUT);

    for (int i = 7; i >= 0; i--) {
        if (byte & (1 << i)) {
            uapi_gpio_set_val(GPIO_12, GPIO_LEVEL_HIGH);
        } else {
            uapi_gpio_set_val(GPIO_12, GPIO_LEVEL_LOW);
        }
        osal_udelay(2);

        uapi_gpio_set_val(GPIO_10, GPIO_LEVEL_HIGH);
        osal_udelay(2);

        uapi_gpio_set_val(GPIO_10, GPIO_LEVEL_LOW);
        osal_udelay(2);
    }

    // 释放SDA线以接收ACK
    uapi_gpio_set_dir(GPIO_12, GPIO_DIRECTION_INPUT);
    uapi_gpio_set_val(GPIO_10, GPIO_LEVEL_HIGH);
    osal_udelay(2);

    uint8_t ack = !uapi_gpio_get_val(GPIO_12);
    uapi_gpio_set_val(GPIO_10, GPIO_LEVEL_LOW);
    osal_udelay(2);

    return ack;
}

// 修改后的MAX_SendData函数
uint32_t MAX_SendData(uint8_t *buffer, uint32_t size) {
    i2c_start();

    // 发送从机地址（写模式）
    uint8_t slave_addr = (I2C_SLAVE2_ADDR << 1) | 0;
    if (!i2c_send_byte(slave_addr)) {
        osal_printk("I2C write: No ACK from slave address\n");
        i2c_stop();
        return 1;
    }

    // 发送数据
    for (uint32_t i = 0; i < size; i++) {
        if (!i2c_send_byte(buffer[i])) {
            osal_printk("I2C write: No ACK from slave for data byte %d\n", i);
            i2c_stop();
            return 1;
        }
    }

    i2c_stop();
    return 0;
}

// 修改后的MAX_Write_Reg函数
uint32_t MAX_Write_Reg(uint8_t regAddr, uint8_t byte) {
    uint8_t buffer[] = {regAddr, byte};
    return MAX_SendData(buffer, sizeof(buffer));
}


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

    MAX_Write_Reg(REG_SPO2_CONFIG,0x27);  // SPO2_ADC range = 4126nA, SPO2 sample rate (100 Hz), LED pulseWidth (400uS)

  
  MAX_Write_Reg(REG_LED1_PA,0x24);//Choose value for ~ 7mA for LED1

  MAX_Write_Reg(REG_LED2_PA,0x24);   // Choose value for ~ 7mA for LED2

  MAX_Write_Reg(REG_PILOT_PA,0x7f);  // Choose value for ~ 25mA for Pilot LED

}

