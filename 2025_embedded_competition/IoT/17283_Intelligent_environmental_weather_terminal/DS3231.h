#ifndef DS3231_H
#define DS3231_H
//函数声明
#include <stdint.h>
uint8_t bcd_to_dec(uint8_t bcd);
uint8_t dec_to_bcd(uint8_t dec);
int ds3231_init(void);
int ds3231_set_datetime(uint8_t year,uint8_t month,uint8_t day,uint8_t weekday,uint8_t hour,uint8_t min,uint8_t sec);
int ds3231_read_time(char *time_str);
#endif