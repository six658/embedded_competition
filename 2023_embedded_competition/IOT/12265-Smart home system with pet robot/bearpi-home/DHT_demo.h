#ifndef __DHT_H
#define __DHT_H

#define u8 unsigned char
#define u16 unsigned short
#define u32 unsigned int

u8 DHT11_Init(void);
void DHT11_Rst(void);
void DHT11_IO_IN(void);
u8 DHT11_Check(void);
u8 DHT11_Read_Bit(void);
u8 DHT11_Read_Byte(void);
u8 DHT11_Read_Data(u8 *temp, u8 *humi);
void DHTTask(void);

#endif
