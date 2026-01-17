#ifndef __MAX30102_H
#define __MAX30102_H
#include "aht20.h"
////////////////////////////////////////////////////////////////////////////////// 	  
//i2c_gpio
#define MAX_SDA_IO0  0
#define MAX_SCL_IO1  1  
#define MAX_I2C_IDX  0
#define MAX_I2C_BAUDRATE 400*1000 //iic work frequency 400k (400*1000) 
#define MAX30102_WRITE_ADDR     ((0x57<<1)|0x00)
#define MAX30102_READ_ADDR      ((0x57<<1)|0x1)



//stm32

#define INTERRUPT_STATUS1 0X00
#define INTERRUPT_STATUS2 0X01
#define INTERRUPT_ENABLE1 0X02
#define INTERRUPT_ENABLE2 0X03

#define FIFO_WR_POINTER 0X04
#define FIFO_OV_COUNTER 0X05
#define FIFO_RD_POINTER 0X06
#define FIFO_DATA 0X07

#define FIFO_CONFIGURATION 0X08
#define MODE_CONFIGURATION 0X09
#define SPO2_CONFIGURATION 0X0A
#define LED1_PULSE_AMPLITUDE 0X0C
#define LED2_PULSE_AMPLITUDE 0X0D

#define MULTILED1_MODE 0X11
#define MULTILED2_MODE 0X12

#define TEMPERATURE_INTEGER 0X1F
#define TEMPERATURE_FRACTION 0X20
#define TEMPERATURE_CONFIG 0X21

#define VERSION_ID 0XFE
#define PART_ID 0XFF



//register addresses
#define REG_INTR_STATUS_1 0x00
#define REG_INTR_STATUS_2 0x01
#define REG_INTR_ENABLE_1 0x02
#define REG_INTR_ENABLE_2 0x03
#define REG_FIFO_WR_PTR 0x04
#define REG_OVF_COUNTER 0x05
#define REG_FIFO_RD_PTR 0x06
#define REG_FIFO_DATA 0x07
#define REG_FIFO_CONFIG 0x08
#define REG_MODE_CONFIG 0x09
#define REG_SPO2_CONFIG 0x0A
#define REG_LED1_PA 0x0C
#define REG_LED2_PA 0x0D
#define REG_PILOT_PA 0x10
#define REG_MULTI_LED_CTRL1 0x11
#define REG_MULTI_LED_CTRL2 0x12
#define REG_TEMP_INTR 0x1F
#define REG_TEMP_FRAC 0x20
#define REG_TEMP_CONFIG 0x21
#define REG_PROX_INT_THRESH 0x30
#define REG_REV_ID 0xFE //get max30102 infomation 
#define REG_PART_ID 0xFF


#define CACHE_NUMS 200
#define PPG_DATA_THRESHOLD 100000 	//检测阈值


#define CACHE_NUMS 150  //缓存数
#define PPG_DATA_THRESHOLD 100000 //检测阈值
#define HEARTRATE_AVR_NUMS  5   //平均值滤波的次数
#define	WAVE_STABLE_NUMS 300

uint32_t MAX_Read_Data(uint8_t regAddr, uint8_t *data, unsigned int dataLen);

uint32_t MAX_Write_Data(uint8_t regAddr, uint8_t data, unsigned int dataLen);

void max30102_init(void);  
void max30102_reset(void);
// void max30102_FIFO_Read_Data(uint8_t *RED_channel_data, uint8_t *IR_channel_data); //读取FIFO 6字节数据
void max30102_FIFO_Read_Data(float *RED_channel_data, float *IR_channel_data);
void maxim_max30102_read_fifo(uint32_t *pun_red_led, uint32_t *pun_ir_led);
float max30102_getSpO2(float *ir_input_data,float *red_input_data,uint16_t cache_nums);
uint16_t max30102_getHeartRate(float *input_data,uint16_t cache_nums);

void max30102_getHeartRate_1(void);
void process_data(int ir_value, int red_value, int* heart_rate, float* spo2);
#endif