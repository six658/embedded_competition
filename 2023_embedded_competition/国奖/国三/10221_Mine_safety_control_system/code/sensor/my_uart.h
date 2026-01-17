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
#include "aht20.h"
#include <stdlib.h>
#include <ctype.h>
#define UART_BUFF_SIZE 512
#define U_SLEEP_TIME   100000

void Uart1Config(void);
void Uart1GpioInit(void);

void Uart2Config(void);
void Uart2GpioInit(void);

void get(char str[]);
void func(int i, char str[], int index);
char* substr(const char *src, int m, int n);
