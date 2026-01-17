#ifndef __DS18B20_H
#define __DS18B20_H 
#include "stm32f10x.h" 

//IO????
#define DS18B20_IO_IN()  {GPIOA->CRL&=0XFFFFF0FF;GPIOA->CRL|=8<<8;}
#define DS18B20_IO_OUT() {GPIOA->CRL&=0XFFFFF0FF;GPIOA->CRL|=3<<8;}


#define	DS18B20_DQ_OUT(x) (x==0)?(GPIO_ResetBits(GPIOA,GPIO_Pin_2)):(GPIO_SetBits(GPIOA,GPIO_Pin_2)); //????	PA2 
   	
u8 DS18B20_Init(void);//???DS18B20
float DS18B20_Get_Temp(void);//????
void DS18B20_Start(void);//??????
void DS18B20_Write_Byte(u8 dat);//??????
u8 DS18B20_Read_Byte(void);//??????
u8 DS18B20_Read_Bit(void);//?????
u8 DS18B20_Check(void);//??????DS18B20
void DS18B20_Rst(void);//??DS18B20    
#endif
