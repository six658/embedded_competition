#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "hi_time.h"
#include "temperature.h"
typedef uint8_t u8;
float _temperature;
float WENDU_SET;
WifiIotGpioValue read_value;
void DS18B20_IO_IN(void)
{
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_FUNC_GPIO_10_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_10, WIFI_IOT_GPIO_DIR_IN);
    IoSetPull(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_PULL_NONE);
}
void DS18B20_IO_OUT(int _value)
{
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_FUNC_GPIO_10_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_10, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_10, _value);
}
void DS18B20_DQ_OUT(int _value)
{
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_FUNC_GPIO_10_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_10, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_10, _value);
}

int DS18B20_DQ_IN(void)
{
    GpioGetInputVal(WIFI_IOT_IO_NAME_GPIO_10,&read_value);
    return  (int)read_value;
}
//复位DS18B20
void DS18B20_Rst(void)
{
	DS18B20_IO_OUT(0); 	//SET PG11 OUTPUT
    //DS18B20_DQ_OUT(0); 	//拉低DQ
    hi_udelay(750);    	//拉低750us
    DS18B20_DQ_OUT(1); 	//DQ=1
	hi_udelay(15);     	//15US
}
//等待DS18B20的回应
//返回1:未检测到DS18B20的存在
//返回0:存在

u8 DS18B20_Check(void)
{
	u8 retry=0;

	DS18B20_IO_IN();	//SET PG11 INPUT
    
    while (DS18B20_DQ_IN()&&retry<200)
	{
		retry++;
		hi_udelay(1);
	};
	if(retry>=200){printf("init time out\n");return 1;}
	else retry=0;
    while ((!DS18B20_DQ_IN())&&retry<240)
	{
		retry++;
		hi_udelay(1);
	};
	if(retry>=240){printf("init time out\n");return 1;}
	return 0;
}
//从DS18B20读取一个位
//返回值：1/0
u8 DS18B20_Read_Bit(void)
{
    u8 data;
	DS18B20_IO_OUT(0);	//SET PG11 OUTPUT
    //DS18B20_DQ_OUT(0);
	hi_udelay(2);
    DS18B20_DQ_OUT(1);
	DS18B20_IO_IN();	//SET PG11 INPUT
	hi_udelay(12);
	if(DS18B20_DQ_IN())data=1;
    else data=0;
    hi_udelay(50);
    return data;
}
//从DS18B20读取一个字节
//返回值：读到的数据
u8 DS18B20_Read_Byte(void)
{
    u8 i,j,dat;
    dat=0;
	for (i=1;i<=8;i++)
	{
        j=DS18B20_Read_Bit();
        dat=(j<<7)|(dat>>1);
    }
    return dat;
}
//写一个字节到DS18B20
//dat：要写入的字节
void DS18B20_Write_Byte(u8 dat)
 {
    u8 j;
    u8 testb;
	DS18B20_IO_OUT(0);	//SET PG11 OUTPUT;
    for (j=1;j<=8;j++)
	{
        testb=dat&0x01;
        dat=dat>>1;
        if (testb)
        {
            DS18B20_DQ_OUT(0);	// Write 1
            hi_udelay(2);
            DS18B20_DQ_OUT(1);
            hi_udelay(60);
        }
        else
        {
            DS18B20_DQ_OUT(0);	// Write 0
           hi_udelay(60);
            DS18B20_DQ_OUT(1);
           hi_udelay(2);
        }
    }
}
//开始温度转换
void DS18B20_Start(void)
{
    DS18B20_Rst();
	DS18B20_Check();
    DS18B20_Write_Byte(0xcc);	// skip rom
    DS18B20_Write_Byte(0x44);	// convert
}

//初始化DS18B20的IO口 DQ 同时检测DS的存在
//返回1:不存在
//返回0:存在
u8 DS18B20_Init(void)
{
    DS18B20_IO_OUT(1);

	DS18B20_Rst();

	return DS18B20_Check();
}
//从ds18b20得到温度值
//精度：0.1C
//返回值：温度值 （-550~1250）
float DS18B20_Get_Temp(void)
{
    u8 temp;
    float _temp;
    u8 TL,TH;
	short tem;
    DS18B20_Start();  			// ds1820 start convert
    DS18B20_Rst();
    DS18B20_Check();
    DS18B20_Write_Byte(0xcc);	// skip rom
    DS18B20_Write_Byte(0xbe);	// convert
    TL=DS18B20_Read_Byte(); 	// LSB
    TH=DS18B20_Read_Byte(); 	// MSB
    if(TH>7)
    {
        TH=~TH;
        TL=~TL;
        temp=0;					//温度为负
    }else temp=1;				//温度为正
    tem=TH; 					//获得高八位
    tem<<=8;
    tem+=TL;					//获得底八位
    _temp = (float)tem*0.0625;
	if(temp)return _temp; 		//返回温度值
	else return _temp;
}
void temperature_test(void)
{
    if(DS18B20_Init())
    {
        printf("DS18B20 init fail\n");
    };
        _temperature = DS18B20_Get_Temp();
        printf("Temperature:%f°c\n",_temperature);
}
