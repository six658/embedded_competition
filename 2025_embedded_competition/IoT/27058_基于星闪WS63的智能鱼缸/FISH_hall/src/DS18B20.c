#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "hi_time.h"
#include "DS18B20.h"



void delay_us(uint32_t us) {
    hi_udelay(us);  // 或使用手动定时器配置
}
WifiIotGpioValue val = {0};
uint8_t read_dq(WifiIotGpioIdx id,WifiIotGpioValue *val)
{
     GpioGetInputVal( id, val);
     return *val;
}
void wd_init(void)
{
    GpioInit();
    IoSetFunc(dq_pin, WIFI_IOT_IO_FUNC_GPIO_10_GPIO);  // 设置GPIO_2为输出模式
  
    dq_out();                             
    dq_out_0();                           
    delay_us(700);                         
    dq_in();                               
    while(read_dq(dq_pin,&val)==0);       
    delay_us(15);                           
    dq_out();                             
    dq_out_0();                           
    delay_us(200);                         
    dq_in();                              
    while(read_dq(dq_pin,&val)==0);       
    delay_us(240);                           
}

uint8_t wd_read_bit(void)
{
    uint8_t data;
    WifiIotGpioValue value = {0};

    dq_out(); 
    dq_out_0();
    delay_us(1); 
    dq_out_1();
    dq_in(); 
    delay_us(8);  

    read_dq(dq_pin,&value);
    if (value)
        data = 1;
    else
        data = 0;
    delay_us(50);
    return data;
 }

uint8_t wd_read_byte(void)
{
    uint8_t i, j, dat;
    dat = 0;
    for (i = 1; i <= 8; i++)
    {
        j = wd_read_bit();
        dat = (j << 7) | (dat >> 1);
    }
    return dat;
}

void wd_write_byte(uint8_t dat)
{
    uint8_t j;
    uint8_t testb;
    dq_out(); 
    for (j = 1; j <= 8; j++)
    {
        testb = dat & 0x01;
        dat = dat >> 1;
        if (testb)
        {
            dq_out_0(); // Write 1
            delay_us(1);
            dq_out_1();
            delay_us(60);
        }
        else
        {
            dq_out_0(); // Write 0
            delay_us(60);
            dq_out_1();
            delay_us(1);
        }
    }
}


float wd_get(void)
{
    uint8_t temp;
    uint8_t TL, TH;
    short tem;
  
    wd_init();
    wd_write_byte(0xcc); // skip rom
    wd_write_byte(0x44); // convert
    
    usleep(750000);

    wd_init();
    wd_write_byte(0xcc); // skip rom
    wd_write_byte(0xbe); // convert

    TL = wd_read_byte(); // LSB
    TH = wd_read_byte(); // MSB

    if (TH > 7)
    {
        TH = ~TH;
        TL = ~TL;
        temp = 0; // 温度为负
    }
    else
        temp = 1; // 温度为正
    tem = TH;     // 获得高八位
    tem <<= 8;
    tem += TL;                // 获得底八位
    tem = (float)tem * 0.625; // 转换
    if (temp)
        return tem/10.0; // 返回温度值
    else
        return -tem/10.0;
}

