#include "aht20.h"
#ifndef _DS3231_H_
#define _DS3231_H_
//------------------------------------
//读写地址位
#define  DS3231_Device_Addr 0xD0
//时钟
#define  DS3231_Second      0x00
#define  DS3231_Minute      0x01
#define  DS3231_Hour        0x02
#define  DS3231_Week        0x03
#define  DS3231_Day         0x04
#define  DS3231_Month       0x05
#define  DS3231_Year        0x06
//闹钟1
#define  Alarm1_Second		0x07
#define  Alarm1_Minute		0x08
#define  Alarm1_Hour		0x09
#define  Alarm1_Data		0x0A
//闹钟2
#define  Alarm2_Minute		0x0B
#define  Alarm2_Hour		0x0C
#define  Alarm2_Data		0x0D
//控制寄存器
#define  Control_Register 	0x0E
#define  Status_Register    0x0F
//温度寄存器
#define  Temperature_Upper	0x11
#define  Temperature_Lower	0x12
#define DS3231_ADDRESS DS3231_Device_Addr
//------------------------------------
// /*读写 单字节 地址单元*/
// unsigned char DS3231_ReadOneByteFromE2PROM(unsigned char Address);//读指定地址单元
// void DS3231_WriteOneByteToE2PROM(unsigned char Address, unsigned char Data);//写指定地址单元


/*数据转换工具*/
unsigned char BCDtoDecimal(unsigned char Data);	//BCD转十进制
unsigned char DecimaltoBCD(unsigned char Data);	//十进制转BCD


/*读写 时间*/
void Check_Time(unsigned char *Time);
void DS3231_SetTime(unsigned char *Time); //以 十进制格式 设置 时间信息
void DS3231_ReadTime(unsigned char *Time);//以 十进制格式 读取 时间信息
//注：Time均指保存时间信息的数组或指针首地址，长度为7，存储格式为：秒、时、分、周、天、月、年
char DS3231_ReadTemperature(void);
void I2C_WriteByte(uint8_t d, uint8_t reg1, uint8_t send_data);
void I2C_ReadBytes(uint8_t d, uint8_t send_data, uint8_t* recvdata, uint8_t revlen);
void I2C_WriteBytes(uint8_t d, uint8_t reg1, uint8_t* send_data, uint8_t slen);
void DS3231_AutoCalibration(void);
#endif