/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include "iot_gpio_ex.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "iot_pwm.h"
#include "hi_pwm.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_i2c.h"
#include "iot_errno.h"
#include "hi_errno.h"
#include "iot_watchdog.h"
#include "hi_i2c.h"
#include "hi_time.h"
#include "iot_gpio.h"
#include "pca9555.h"

// #define PCA9555_ADDRESS 0x20    //地址格式： 0100 A2 A1 A0 R/!W

// #define PCA9555_READ_ADDR     (0X41)
// #define PCA9555_WRITE_ADDR    (0X40)
// #define WRITELEN  2

// /* 定义PAC9555的寄存器地址 */
// #define	PCA9555_REG_IN0     0x00 // 输入寄存器0地址
// #define	PCA9555_REG_IN1     0x01 // 输入寄存器1地址
// #define	PCA9555_REG_OUT0    0x02 // 输出寄存器0地址
// #define	PCA9555_REG_OUT1    0x03 // 输出寄存器1地址
// #define	PCA9555_REG_POL0    0x04 // 极性反转寄存器0地址(PIN脚为输入时有效)
// #define	PCA9555_REG_POL1    0x05 // 极性反转寄存器1地址
// #define	PCA9555_REG_CFG0    0x06 // 方向配置寄存器0地址
// #define	PCA9555_REG_CFG1    0x07 // 方向配置寄存器1地址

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



uint32_t PCA_WriteReg(uint8_t reg_addr, uint8_t reg_val)
{
    uint8_t buffer[2];
    
    buffer[0] = reg_addr;
    buffer[1] = reg_val;

    uint32_t retval = IoTI2cWrite(PCA5555_I2C_IDX, PCA9555_WRITE_ADDR, buffer, 2);
    if (retval != IOT_SUCCESS) {
        printf("IoTI2cWrite failed\n");
        return retval;
    }
    return IOT_SUCCESS;
}

void PCA9685_Write(uint8_t addr,uint8_t data)
{
    uint8_t buffer[2];
    buffer[0] = addr;
    buffer[1] = data;
    IoTI2cWrite(PCA5555_I2C_IDX, PCA9685_WRITE_ADDR, buffer, 2);
}


void PCA9685_setPWM(u8 num,u32 on,u32 off)  //调用示例  PCA9685_setPWM(0,0,2048);
{
    uint8_t buffer[5];
    buffer[0] = LED0_ON_L+4*num;
    buffer[1] = on&0xFF;
    buffer[2] = on>>8;
    buffer[3] = off&0xFF;
    buffer[4] = off>>8;
    IoTI2cWrite(PCA5555_I2C_IDX, PCA9685_WRITE_ADDR, buffer, 5);
}

void InitPCA9685(void)
{
    // IoTI2cInit(0, IOT_I2C_IDX_BAUDRATE); /* baudrate: 400000 */
    // IoTI2cSetBaudrate(0, IOT_I2C_IDX_BAUDRATE);
    // IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_I2C0_SDA);
    // IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_I2C0_SCL);
    PCA9685_Write(PCA_Model,0x00);

    uint8_t prescale,oldmode,newmode;
	double prescaleval;
	double freq = 50.0f;
	
	prescaleval = 25000000;
	prescaleval /= 4096;
	prescaleval /= freq;
	prescaleval -= 1;
	prescale = (uint8_t)(prescaleval+0.5f);
	// oldmode = PCA9685_Read(PCA_Model);
    oldmode = 0x00;
	
	newmode = (oldmode&0x7F)|0x10;
	PCA9685_Write(PCA_Model,newmode);
	PCA9685_Write(PCA_Pre,prescale);
	PCA9685_Write(PCA_Model,oldmode);
	hi_sleep(50);
	PCA9685_Write(PCA_Model,oldmode|0xa1);

    PCA9685_setPWM(0,0,577);
}

// void InitPCA9685(void)
// {
//      IoTI2cInit(0, IOT_I2C_IDX_BAUDRATE); /* baudrate: 400000 */
//     IoTI2cSetBaudrate(0, IOT_I2C_IDX_BAUDRATE);
//     IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_I2C0_SDA);
//     IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_I2C0_SCL);

//     PCA_WriteReg(PCA9555_REG_CFG0, 0x00);
//     PCA_WriteReg(PCA9555_REG_CFG1, 0x00); 

//     PCA_WriteReg(PCA9555_REG_OUT0,0x00);
//     PCA_WriteReg(PCA9555_REG_OUT1,0x00);   
// }



void PCA_MainThread(void)
{
    InitPCA9555();
    while (1) {
       
    }
}

void PCA_CreateThread(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();
    attr.name = "PCA95555Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 5 * 1024; // 堆栈大小5*1024
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)PCA_MainThread, NULL, &attr) == NULL) {
        printf("Failed to create Pca9555Task!\n");
    }
}

APP_FEATURE_INIT(PCA_CreateThread);