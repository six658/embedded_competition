#ifndef __ADXL345_H__
#define __ADXL345_H__

#include <stdio.h>
#include <math.h>

typedef unsigned char uint8_t;
#define IIC_SDA_PORT WIFI_IOT_IO_NAME_GPIO_5
#define IIC_SDA_FUNC WIFI_IOT_IO_FUNC_GPIO_5_GPIO
#define IIC_SDA_READ WIFI_IOT_GPIO_IDX_5
#define IIC_SCL_PORT WIFI_IOT_IO_NAME_GPIO_6
#define IIC_SCL_FUNC WIFI_IOT_IO_FUNC_GPIO_6_GPIO

//寄存器地址映射
#define DEVICE_ID 0X00  //器件ID,0XE5
#define THRESH_TAP 0X1D //敲击阀值
#define OFSX 0X1E
#define OFSY 0X1F
#define OFSZ 0X20
#define DUR 0X21
#define Latent 0X22
#define Window 0X23
#define THRESH_ACK 0X24
#define THRESH_INACT 0X25
#define TIME_INACT 0X26
#define ACT_INACT_CTL 0X27
#define THRESH_FF 0X28
#define TIME_FF 0X29
#define TAP_AXES 0X2A
#define ACT_TAP_STATUS 0X2B
#define BW_RATE 0X2C
#define POWER_CTL 0X2D
#define INT_ENABLE 0X2E
#define INT_MAP 0X2F
#define INT_SOURCE 0X30
#define DATA_FORMAT 0X31
#define DATA_X0 0X32
#define DATA_X1 0X33
#define DATA_Y0 0X34
#define DATA_Y1 0X35
#define DATA_Z0 0X36
#define DATA_Z1 0X37
#define FIFO_CTL 0X38
#define FIFO_STATUS 0X39

//0X0B TO OX1F Factory Reserved
//如果ALT ADDRESS脚(12脚)接地,ADXL地址为0X53(不包含最低位).
//如果接V3.3,则ADXL地址为0X1D(不包含最低位).
//接V3.3,转为读写地址后,为0X3B和0X3A(如果接GND,则为0XA7和0XA6)
#define ADXL_READ 0X3B
#define ADXL_WRITE 0X3A

/**********************ADXL345任务****************/
#define ADXL_TASK_name "ADXL_TASK"
#define ADXL_TASK_attr_bits 0U
#define ADXL_TASK_cb_mem NULL
#define ADXL_TASK_cb_size 0U
#define ADXL_TASK_stack_mem NULL
#define ADXL_TASK_stack_size 1024 * 4
#define ADXL_TASK_priority 10

void SDA_OUT(void);
void SDA_IN(void);
void IIC_Start(void);
void IIC_Stop(void);
uint8_t IIC_Wait_Ack(void);
void IIC_Ack(void);
void IIC_NAck(void);
void IIC_Send_Byte(uint8_t txd);
uint8_t IIC_Read_Byte(uint8_t ack);
uint8_t ADXL345_Init(void);
void ADXL345_WR_Reg(uint8_t addr, uint8_t val);
uint8_t ADXL345_RD_Reg(uint8_t addr);
void ADXL345_RD_Avval(short *x, short *y, short *z);
void ADXL345_RD_XYZ(short *x, short *y, short *z);
void ADXL345_AUTO_Adjust(short *xval, short *yval, short *zval);
void ADXL345_Read_Average(short *x, short *y, short *z, uint8_t times);
short ADXL345_Get_Angle(float x, float y, float z, uint8_t dir);
void data_pros(void);

void ADXL345_task(void);

#define ADXL345_FALL_ORDER "FALL" //报警发送F字符串

#endif