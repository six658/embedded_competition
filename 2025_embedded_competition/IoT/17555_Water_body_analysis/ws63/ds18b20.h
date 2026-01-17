#ifndef _DS18B20_H_
#define _DS18B20_H_

#include <stdint.h>
#include "errcode.h"


#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

uint8_t ds18b20_init(void);//初始化DS18B20
short ds18b20_get_temp(void);//获取温度
void ds18b20_start(void);//开始温度转换
void ds18b20_write_byte(uint8_t dat);//写入一个字节
uint8_t ds18b20_read_byte(void);//读出一个字节
uint8_t ds18b20_read_bit(void);//读出一个位
void ds18b20_mode(uint8_t mode);//DS18B20引脚输出模式控制
uint8_t ds18b20_check(void);//检测是否存在DS18B20
void ds18b20_rst(void);//复位ds18b20
void print_ds(float temp);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif 
#endif