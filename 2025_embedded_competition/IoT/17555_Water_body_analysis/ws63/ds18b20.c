#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "gpio.h"
#include "ds18b20.h"
#include <stdint.h>

#define DS18B20_IO    11
#define OUT 1
#define IN  0

#define DS18B20_High    uapi_gpio_set_val(DS18B20_IO, GPIO_LEVEL_HIGH);
#define DS18B20_Low     uapi_gpio_set_val(DS18B20_IO, GPIO_LEVEL_LOW);

uint8_t ds18b20_init(void);//初始化DS18B20
short ds18b20_get_temp(void);//获取温度
void ds18b20_start(void);//开始温度转换
void ds18b20_write_byte(uint8_t dat);//写入一个字节
uint8_t ds18b20_read_byte(void);//读出一个字节
uint8_t ds18b20_read_bit(void);//读出一个位
void ds18b20_mode(uint8_t mode);//DS18B20引脚输出模式控制
uint8_t ds18b20_check(void);//检测是否存在DS18B20
void ds18b20_rst(void);//复位ds18b20

void ds18b20_rst(void)
{
    ds18b20_mode(OUT);
    DS18B20_Low;
    osal_udelay(750);
    DS18B20_High;
    osal_udelay(30);
}

/**
 * 检查DS18B20传感器是否存在
 * @return 0: 传感器存在且响应正常; 1: 传感器不存在或通信错误
 */
uint8_t ds18b20_check(void)
{
    uint8_t retry = 0;
    ds18b20_mode(IN);
    // 等待传感器拉低总线表示存在响应
    while (uapi_gpio_get_val(DS18B20_IO) && retry < 200)
    {
        retry++;
        osal_udelay(1);
    };
    if (retry >= 200)return 1;  // 超时，传感器不存在
    else retry = 0;
    // 等待传感器释放总线
    while (!uapi_gpio_get_val(DS18B20_IO) && retry < 240)
    {
        retry++;
        osal_udelay(1);
    };
    if (retry >= 240)return 1;  // 超时，通信错误
    return 0;  // 传感器存在且响应正常
}


uint8_t ds18b20_read_bit(void)
{
    uint8_t data;
    ds18b20_mode(OUT);
    DS18B20_Low;
    osal_udelay(2);
    DS18B20_High;
    ds18b20_mode(IN);
    osal_udelay(10);
    if(uapi_gpio_get_val(DS18B20_IO))data=1;
    else data=0;
    osal_udelay(55);
    return data;
}

uint8_t ds18b20_read_byte(void)
{
    uint8_t i,j,dat;
    dat=0;
    for (i=1;i<=8;i++) 
	{
        j=ds18b20_read_bit();
        dat=(j<<7)|(dat>>1);
    }						    
    return dat;
}

//写一个字节到DS18B20
//dat：要写入的字节
void ds18b20_write_byte(uint8_t dat)
 {             
    uint8_t j;
    uint8_t testb;
	ds18b20_mode(OUT);	//SET OUTPUT;
    for (j=1;j<=8;j++) 
	{
        testb=dat&0x01;
        dat=dat>>1;
        if (testb) 
        {
            DS18B20_Low;	// Write 1
            osal_udelay(2);                            
            DS18B20_High;
            osal_udelay(60);            
        }
        else 
        {
            DS18B20_Low;	// Write 0
            osal_udelay(80);      
            DS18B20_High;
            osal_udelay(2);                     
        }
    }
}

//开始温度转换
void ds18b20_start(void) 
{   						               
    ds18b20_rst();	   
	ds18b20_check();	 
    ds18b20_write_byte(0xcc);	// skip rom
    ds18b20_write_byte(0x44);	// convert
} 

uint8_t ds18b20_init(void)
{
    uapi_pin_set_mode(DS18B20_IO, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(DS18B20_IO, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(DS18B20_IO, GPIO_LEVEL_HIGH);

    ds18b20_rst();
    return ds18b20_check();
}

//从ds18b20得到温度值
//精度：0.1C
//返回值：温度值 （-550~1250）
short ds18b20_get_temp(void)
{
    uint8_t temp;
    uint8_t TL,TH;
	short tem;
    ds18b20_start();  			// ds1820 start convert
    osal_msleep(750);
    ds18b20_rst();
    ds18b20_check();
    ds18b20_write_byte(0xcc);	// skip rom
    ds18b20_write_byte(0xbe);	// convert
    TL=ds18b20_read_byte(); 	// LSB   
    TH=ds18b20_read_byte(); 	// MSB  
	    	  
    if(TH>7)
    {
        TH=~TH;
        TL=~TL; 
        temp=0;					//温度为负  
    }else temp=1;				//温度为正	  	  
    tem=TH; 					//获得高八位
    tem<<=8;    
    tem+=TL;					//获得底八位
    tem=(float)tem*0.625;		//转换     
	if(temp)return tem; 		//返回温度值
	else return -tem;    
}

void ds18b20_mode(uint8_t mode)
{
    uapi_pin_set_mode(DS18B20_IO, HAL_PIO_FUNC_GPIO);
    if(mode)
    {
        uapi_gpio_set_dir(DS18B20_IO, GPIO_DIRECTION_OUTPUT);
    }
    else
    {
        uapi_gpio_set_dir(DS18B20_IO, GPIO_DIRECTION_INPUT);
    }
}

void print_ds(float temp) {
    int int_part = (int)temp;
    int decimal_part = (int)((temp - int_part) * 100);
    
    // 边界值处理
    if (decimal_part >= 100) {
        decimal_part = 99;
        int_part++;
    } else if (decimal_part < 0) {
        decimal_part = 0;
    }
    
    // 使用整数格式打印（避免%f）
    osal_printk("temperature: %d.%02d\r\n", int_part, decimal_part);
}