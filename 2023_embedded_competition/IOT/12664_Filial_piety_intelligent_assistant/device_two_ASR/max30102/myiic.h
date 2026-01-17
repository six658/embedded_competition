#ifndef __MAX30102_H
#define __MAX30102_H
// #include "sys.h"
#include <stdint.h>
#include "iot_gpio_ex.h"
#include "iot_gpio.h"


typedef uint32_t  u32;
typedef uint16_t u16;
typedef uint8_t  u8;
   	   		   
//IO方向设置
#define SDA_IN()  {IoTGpioSetDir(0,IOT_GPIO_DIR_IN);}	
#define SDA_OUT() {IoTGpioSetDir(0,IOT_GPIO_DIR_OUT);}

//IO操作函数	 
#define IIC_SCL(n)    IoTGpioSetOutputVal(1, n); //SCL
#define IIC_SDA(n)    IoTGpioSetOutputVal(0, n); //SDA	 
#define READ_SDA    0   //PBin(8)  //输入SDA 

//IIC所有操作函数
void IIC_Init(void);                //初始化IIC的IO口				 
void IIC_Start(void);				//发送IIC开始信号
void IIC_Stop(void);	  			//发送IIC停止信号
void IIC_Send_Byte(u8 txd);			//IIC发送一个字节
u8 IIC_Read_Byte(unsigned char ack);//IIC读取一个字节
u8 IIC_Wait_Ack(void); 				//IIC等待ACK信号
void IIC_Ack(void);					//IIC发送ACK信号
void IIC_NAck(void);				//IIC不发送ACK信号

void IIC_Write_One_Byte(u8 daddr,u8 addr,u8 data);
void IIC_Read_One_Byte(u8 daddr,u8 addr,u8* data);

void IIC_WriteBytes(u8 WriteAddr,u8* data,u8 dataLength);
void IIC_ReadBytes(u8 deviceAddr, u8 writeAddr,u8* data,u8 dataLength);
#endif
















