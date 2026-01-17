#include "pca9685.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include "iot_gpio_ex.h"
#include "hi_i2c.h"
#include "hi_errno.h"

#define PCA_Addr 0x80
#define PCA_Model 0x00
#define LED0_ON_L 0x06
#define LED0_ON_H 0x07
#define LED0_OFF_L 0x08
#define LED0_OFF_H 0x09
#define PCA_Pre 0xFE


#define PCA9685_I2C_IDX       HI_I2C_IDX_0
#define PCA9685_READ_ADDR     ((PCA_Addr<<1)+1)
#define PCA9685_Write_ADDR    (PCA_Addr)



static void write8(uint8_t reg, uint8_t value) {
    value = value & 0xFF;

    uint8_t buffer[] = { 
        reg, 
        value
    };

    hi_i2c_data data = { 0 };
    data.send_buf = buffer;
    data.send_len = sizeof(buffer);

    uint32_t retval = hi_i2c_write(PCA9685_I2C_IDX, PCA9685_Write_ADDR , &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("hi_i2c_write(%02X) failed, %0X!\n", buffer[0], retval);
    }
}

static uint32_t readuint8_t(uint8_t reg, uint8_t *out_value) {
    hi_i2c_data data = { 0 };

    uint8_t buffer[] = { reg };
    data.receive_buf = buffer;
    data.receive_len = sizeof(buffer);

    uint32_t retval = hi_i2c_read(PCA9685_I2C_IDX, PCA9685_READ_ADDR, &data);
    if (retval != HI_ERR_SUCCESS) {
        printf("hi_i2c_read() failed, %0X!\n", retval);
        return retval;
    }

    *out_value = data.receive_buf[0];

    return HI_ERR_SUCCESS;
}

 void PCA9685_Init(float hz,uint8_t angle) {
    int off = 0;
    
	write8(PCA_Model,0x00);
	PCA9685_setFreq(hz);
	off = (int)(145+angle*2.4);
	PCA9685_setPWM(0,0,off);
	PCA9685_setPWM(1,0,off);
	PCA9685_setPWM(2,0,off);
	PCA9685_setPWM(3,0,off);
	PCA9685_setPWM(4,0,off);
	PCA9685_setPWM(5,0,off);
	PCA9685_setPWM(6,0,off);
	PCA9685_setPWM(7,0,off);
	PCA9685_setPWM(8,0,off);
	PCA9685_setPWM(9,0,off);
	PCA9685_setPWM(10,0,off);
	PCA9685_setPWM(11,0,off);
	PCA9685_setPWM(12,0,off);
	PCA9685_setPWM(13,0,off);
	PCA9685_setPWM(14,0,off);
	PCA9685_setPWM(15,0,off);

	TaskMsleep(100);
}

 void PCA9685_setFreq(float freq) {
	uint8_t prescale,oldmode,newmode;
	
	double prescaleval;
	
	//freq *= 0.92;
	prescaleval = 25000000;
	prescaleval /= 4096;
	prescaleval /= freq;
	prescaleval -= 1;
	prescale = floor(prescaleval+0.5f);
	oldmode = readuint8_t(PCA_Model, &oldmode);
	newmode = (oldmode&0x7F)|0x10;
	write8(PCA_Model,newmode);
	write8(PCA_Pre,prescale);
	write8(PCA_Model,oldmode);
	TaskMsleep(5);
	write8(PCA_Model,oldmode|0xa1);
}

 void PCA9685_setPWM(uint8_t channel, uint16_t on, uint16_t off) {
    write8(LED0_ON_L + 4 * channel, on & 0xFF);
    write8(LED0_ON_H + 4 * channel, on >> 8);
    write8(LED0_OFF_L + 4 * channel, off & 0xFF);
    write8(LED0_OFF_H + 4 * channel, off >> 8);
}




void setAngle(uint8_t num,uint8_t angle)
{
	uint32_t off = 0;
	off = (uint32_t)(158+angle*2.2);
	PCA9685_setPWM(num,0,off);
}