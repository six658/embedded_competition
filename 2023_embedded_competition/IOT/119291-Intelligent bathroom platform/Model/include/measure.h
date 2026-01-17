#ifndef __measure_H__
#define __measure_H__

/***************************************************************
* 名		称: GasStatus_ENUM
* 说    明：枚举状态结构体
***************************************************************/

typedef struct
{
	float    Lux;							//光照强度
	float    Humidity;        //湿度
	float    Temperature;     //温度
} Measure;



/* 寄存器宏定义 --------------------------------------------------------------------*/
#define SHT30_Addr 0x44

#define BH1750_Addr 0x23


void Measure_Init(void);
void Measure_Read_Data(Measure *ReadData);


#endif /* __E53_IA1_H__ */