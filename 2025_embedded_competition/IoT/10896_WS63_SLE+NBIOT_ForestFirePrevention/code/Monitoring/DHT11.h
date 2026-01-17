#ifndef __DHT11_H
#define __DHT11_H

#define OUT 0 // 输出模式
#define IN 1  // 输入模式

void OneWire_Set(void);
void OneWire_Clr(void);
void OneWire_Start(void);
unsigned char OneWire_ReadBit(void);
unsigned char OneWire_Read(void);
void OneWire_Init(unsigned char state);

void DHT11_Read_Byte(unsigned char data[4]);
void DHT11_Init(void);

#endif /* __DHT11_H */