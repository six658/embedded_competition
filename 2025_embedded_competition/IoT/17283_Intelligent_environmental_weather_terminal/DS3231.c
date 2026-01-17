#include "DS3231.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "hi_i2c.h"
#include "hi_errno.h"
#include "hi_io.h"
#include "hi_gpio.h"
#define DS3231_ADDR 0xD0//DS3231 I2C地址
#define I2C_IDX HI_I2C_IDX_0//使用I2C控制器0
#define I2C_BAUDRATE 400000//I2C波特率100kHz
// DS3231寄存器地址
#define DS3231_SEC_REG    0x00//DS3231时间寄存器从0x00开始
#define DS3231_MIN_REG    0x01
#define DS3231_HOUR_REG   0x02
#define DS3231_DAY_REG    0x03//星期
#define DS3231_DATE_REG   0x04//日
#define DS3231_MON_REG    0x05//月/世纪
#define DS3231_YEAR_REG   0x06//年
#define GPIO13 13
#define GPIO14 14
// BCD码转十进制
uint8_t bcd_to_dec(uint8_t bcd){
    return ((bcd>>4)*10)+(bcd&0x0F);
}
// 十进制转BCD码
uint8_t dec_to_bcd(uint8_t dec){
    return ((dec/10)<<4)|(dec%10);
}
// I2C初始化
int ds3231_init(void){
    hi_gpio_init();
    //gpio_14 复用为 I2C_SCL
    hi_io_set_pull(HI_IO_NAME_GPIO_4,HI_IO_PULL_UP);
    hi_io_set_func(GPIO14,HI_IO_FUNC_GPIO_14_I2C0_SCL);
    //gpio_13 复用为 I2C_SDA
    hi_io_set_pull(HI_IO_NAME_GPIO_3,HI_IO_PULL_UP);
    hi_io_set_func(GPIO13,HI_IO_FUNC_GPIO_13_I2C0_SDA);
    if (hi_i2c_init(I2C_IDX,I2C_BAUDRATE)!=HI_ERR_SUCCESS){
        return HI_ERR_FAILURE;
    }
    return HI_ERR_SUCCESS;
}
//设置时间
int ds3231_set_datetime(uint8_t year,uint8_t month,uint8_t day,uint8_t weekday,uint8_t hour,uint8_t min,uint8_t sec){
    //DS3231时间寄存器从0x00开始连续写入7字节
    uint8_t tx_data[8]={
        DS3231_SEC_REG,//起始寄存器地址0x00
        dec_to_bcd(sec&0x7F),//秒bit7未使用
        dec_to_bcd(min&0x7F),//分
        dec_to_bcd(hour&0x3F),//时24小时制，bit6=0
        dec_to_bcd(weekday&0x07),//星期
        dec_to_bcd(day&0x3F),//日
        dec_to_bcd(month&0x1F)|((year>=100)?0x80:0),//月（bit7=世纪标志）
        dec_to_bcd(year%100)//年
    };
    hi_i2c_data i2c_data={
        .send_buf=tx_data,
        .send_len=sizeof(tx_data),
        .receive_buf=NULL,
        .receive_len=0
    };
    return hi_i2c_write(I2C_IDX,DS3231_ADDR,&i2c_data);
}
//读取时间
int ds3231_read_time(char *time_str){
    uint8_t reg_addr=DS3231_SEC_REG;
    uint8_t rx_data[7]={0};
    hi_i2c_data i2c_data={
        .send_buf=&reg_addr,
        .send_len=1,
        .receive_buf=rx_data,
        .receive_len=7
    };
    if (hi_i2c_writeread(I2C_IDX,DS3231_ADDR,&i2c_data)!=HI_ERR_SUCCESS){
        return HI_ERR_FAILURE;
    }
    //解析时间
    printf("Raw: %02X %02X %02X %02X %02X %02X %02X\n",rx_data[0],rx_data[1],rx_data[2],rx_data[3],rx_data[4],rx_data[5],rx_data[6]);
    uint8_t century=(rx_data[5]&0x80)?100:0;//Bit7=1表示21世纪（2000+100=2100）
    uint8_t sec=bcd_to_dec(rx_data[0]&0x7F);
    uint8_t min=bcd_to_dec(rx_data[1]&0x7F);
    uint8_t hour=bcd_to_dec(rx_data[2]&0x3F);
    uint8_t day=bcd_to_dec(rx_data[4]&0x3F);
    uint8_t month=bcd_to_dec(rx_data[5]&0x1F);
    uint8_t year=bcd_to_dec(rx_data[6])+century;//处理世纪
    snprintf(time_str,20,"20%02d-%02d-%02d %02d:%02d:%02d",year,month,day,hour,min,sec);
    return HI_ERR_SUCCESS;
}