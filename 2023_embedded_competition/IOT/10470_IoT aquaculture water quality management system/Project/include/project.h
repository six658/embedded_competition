#ifndef TIME_SELF_H
#define TIME_SELF_H

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_adc.h"
#include "wifiiot_uart.h"

struct PH_DATA{
    float SET;  //设置
	float CHANGE;

	float LAST;  //59分时数据

	float REAL;    //实时数据
    uint8_t MODEL;     //PH模式设置
    
    int mule_time;
};

struct ORP_DATA{

    int WEI;    //危险
    float BEST;  //差值

	float LAST;  //上一次59分时数据
    float SET;  //设置
float CHANGE;
    float REAL;  //

};
struct TIME_DATA{
	int Hour;
	int Minute;
	int Second;

    int SET_Hour;
	int SET_Minute;
    int SET_Second;
};

struct RTC_TimeTypeDef
{
  uint8_t Hours;            /*!< Specifies the RTC Time Hour.
                                 This parameter must be a number between Min_Data = 0 and Max_Data = 23 */

  uint8_t Minutes;          /*!< Specifies the RTC Time Minutes.
                                 This parameter must be a number between Min_Data = 0 and Max_Data = 59 */

  uint8_t Seconds;          /*!< Specifies the RTC Time Seconds.
                                 This parameter must be a number between Min_Data = 0 and Max_Data = 59 */

};

struct sys_time {
    unsigned int year;
    unsigned int month;
    unsigned int day;
    unsigned int hour;
    unsigned int min;
    unsigned int sec;
};

//extern struct RTC_TimeTypeDef Nowdate;
//extern struct RTC_TimeTypeDef Setdate;



extern struct PH_DATA PH;
extern struct ORP_DATA OPR;
extern struct TIME_DATA TM;

extern volatile unsigned int systime;//系统时间
extern volatile unsigned int time_add;//系统时间

extern int run_stafge;//运行标志位
extern int read_stage;//59分数据读取标志位


void Data_init(void);
void TIME_SET(void);

#endif