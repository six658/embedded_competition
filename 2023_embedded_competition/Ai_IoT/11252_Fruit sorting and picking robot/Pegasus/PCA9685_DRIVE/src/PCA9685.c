#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_errno.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_i2c.h"
#include "iot_i2c_ex.h"
#include "PCA9685.h"

void PCA9685_Init(float hz,uint8_t angle)
{
	uint16_t off = 0;
	PCA9685_Write(PCA_Model,0x00);
	PCA9685_setFreq(hz);
	off = (uint16_t)(102+angle*2.28);
//	PCA9685_setPWM(0,0,off);
	PCA9685_setPWM(1,0,102+45*2.28);
	PCA9685_setPWM(2,0,off);
	PCA9685_setPWM(3,0,off);
	PCA9685_setPWM(4,0,off);
	PCA9685_setPWM(5,0,off);
//	PCA9685_setPWM(6,0,off);
//	PCA9685_setPWM(7,0,off);
//	PCA9685_setPWM(8,0,off);
//	PCA9685_setPWM(9,0,off);
//	PCA9685_setPWM(10,0,off);
//	PCA9685_setPWM(11,0,off);
//	PCA9685_setPWM(12,0,off);
//	PCA9685_setPWM(13,0,off);
//	PCA9685_setPWM(14,0,off);
//	PCA9685_setPWM(15,0,off);

	usleep(1000000);
	
}

void PCA9685_Write(uint8_t addr,uint8_t data)
{
	uint32_t status = 0;
	uint8_t send_buf[]={addr,data};
	WifiIotI2cData nt3h1101_i2c_data1 = {0};
	nt3h1101_i2c_data1.sendBuf = send_buf;
    nt3h1101_i2c_data1.sendLen = 2;
	status=IoTI2cWrite(WIFI_IOT_I2C_IDX_1, PCA_Addr, nt3h1101_i2c_data1.sendBuf, nt3h1101_i2c_data1.sendLen);
	if (status != 0)
    {
        printf("===== Error: I2C write status1 = 0x%x! =====\r\n", status);
    }
}


uint8_t PCA9685_Read(uint8_t addr)
{
	uint32_t status = 0;
	uint8_t data=0,buffer[]={addr};
	WifiIotI2cData nt3h1101_i2c_data2 = {0};
	nt3h1101_i2c_data2.sendBuf = buffer;
    nt3h1101_i2c_data2.sendLen = 1;
	nt3h1101_i2c_data2.receiveBuf = &data;
    nt3h1101_i2c_data2.receiveLen = 1;

	status=IoTI2cWrite(WIFI_IOT_I2C_IDX_1, PCA_Addr, nt3h1101_i2c_data2.sendBuf, nt3h1101_i2c_data2.sendLen);//&nt3h1101_i2c_data2
	if (status != 0)
    {
        printf("===== Error: I2C write status2 = 0x%x! =====\r\n", status);
        return 0;
    }
	usleep(50);
	status=IoTI2cRead(WIFI_IOT_I2C_IDX_1, PCA_Addr|0x01, nt3h1101_i2c_data2.receiveBuf, nt3h1101_i2c_data2.receiveLen);
	if (status != 0)
    {
        printf("===== Error: I2C Read status1 = 0x%x! =====\r\n", status);
        return 0;
    }
	usleep(50);
	return data;
}

void PCA9685_setPWM(uint8_t num,uint16_t on,uint16_t off)
{
	uint32_t status = 0;
	uint8_t send_buf[5]={0};
	send_buf[0]=LED0_ON_L+4*num;
	send_buf[1]=on&0xFF;
	send_buf[2]=on>>8;
	send_buf[3]=off&0xFF;
	send_buf[4]=off>>8;
	WifiIotI2cData nt3h1101_i2c_data3 = {0};
	nt3h1101_i2c_data3.sendBuf = send_buf;
    nt3h1101_i2c_data3.sendLen = 5;
	status=IoTI2cWrite(WIFI_IOT_I2C_IDX_1, PCA_Addr, nt3h1101_i2c_data3.sendBuf, nt3h1101_i2c_data3.sendLen);
	if (status != 0)
    {
        printf("===== Error: I2C write status3 = 0x%x! =====\r\n", status);
    }
}

void PCA9685_setFreq(float freq)
{
	uint8_t prescale,oldmode,newmode;
	
	double prescaleval;
	
	//freq *= 0.92;
	prescaleval = 25000000;
	prescaleval /= 4096;
	prescaleval /= freq;
	prescaleval -= 1;
	prescale = floor(prescaleval+0.5f);
	oldmode = PCA9685_Read(PCA_Model);
	
	newmode = (oldmode&0x7F)|0x10;
	PCA9685_Write(PCA_Model,newmode);
	PCA9685_Write(PCA_Pre,prescale);
	PCA9685_Write(PCA_Model,oldmode);
	usleep(5000);
	PCA9685_Write(PCA_Model,oldmode|0xa1);
}

void setAngle(uint8_t num,uint8_t angle)
{
	uint16_t off = 0;
	off = (uint16_t)(102+angle*2.28);
	PCA9685_setPWM(num,0,off);
}
