#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include <SC16IS7xx.h>
#include "SC16IS7xxConf.h"
#include "hi_i2c.h"
void GSM_send(uint8_t x)
{
    const char *AT = "AT\r\n";
    const char *AT_F = "AT&F\r\n";
    const char *AT_CSCS = "AT+CSCS=\"GSM\"\r\n";
    const char *AT_CMGF = "AT+CMGF=1\r\n";
    const char *AT_CMGS = "AT+CMGS=\"8615090072812\"\r\n";//\"150xxxxxxx\"\r\n    "AT+CMGS=\"150xxxxxxx\"\r\n"
    const char *massage_temp = "warning:the temp is unnormal\r\n";
    const char *massage_dry = "warning:the soil is dry.\r\n";
    const char *massage_light = "warning:the sun is light.\r\n";
    unsigned char end[1] ={0x1a} ;
    uint32_t count = 0;
    uint32_t len = 0;
    unsigned char uartReadBuff[100] = {0};
        sc16is7xxDataWrite(0,(uint8_t*)AT,5);
        usleep(500000);
        sc16is7xxDataWrite(0,(uint8_t*)AT_F,7);
        usleep(500000);
        sc16is7xxDataWrite(0,(uint8_t*)AT_CSCS,16);
        usleep(500000);
        sc16is7xxDataWrite(0,(uint8_t*)AT_CMGF,12);
        usleep(500000);
        sc16is7xxDataWrite(0,(uint8_t*)AT_CMGS,26);
        usleep(500000);
        switch (x)
        {
        case 1:sc16is7xxDataWrite(0, (uint8_t*)massage_temp,31 );
            break;
        case 2:sc16is7xxDataWrite(0, (uint8_t*)massage_dry,27 );
            break;
        case 3:sc16is7xxDataWrite(0, (uint8_t*)massage_light,28 );
            break;
        default:
            break;
        }
       usleep(2000000);
       sc16is7xxDataWrite(0,(uint8_t*)end,1);
}