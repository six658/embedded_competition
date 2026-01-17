
#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_errno.h"
#include "hi_types_base.h"
#include "hi_i2c.h"
#include "PCA9685.h"



void PCA9685_Write(uint8_t addr,uint8_t data)
{
    uint8_t buffer[2];
    buffer[0] = addr;
    buffer[1] = data;
    IoTI2cWrite(PCA5555_I2C_IDX, PCA9685_WRITE_ADDR, buffer, 2);
}


void PCA9685_setPWM(uint8_t num,uint32_t on,uint32_t off)  //调用示例  PCA9685_setPWM(0,0,2048);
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
//-------------PCA9555之后不用写-------------------------
    // IoTI2cInit(0, IOT_I2C_IDX_BAUDRATE); /* baudrate: 400000 */
    // IoTI2cSetBaudrate(0, IOT_I2C_IDX_BAUDRATE);
    // IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_I2C0_SDA);
    // IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_I2C0_SCL);
//-------------PCA9555之后不用写-------------------------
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

    PCA9685_setPWM(0,0,315);//  (500~1000)/10000=X/4096  X为这里给的占空比,中点约为315    265--365
}