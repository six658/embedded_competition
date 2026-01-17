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
#include "bsp_uart.h"

#define UART1_GPIO_TX           IOT_IO_NAME_GPIO_0
#define UART1_GPIO_RX           IOT_IO_NAME_GPIO_1
#define UART2_GPIO_TX           IOT_IO_NAME_GPIO_11
#define UART2_GPIO_RX           IOT_IO_NAME_GPIO_12

void UART1_Init(void)
{
    uint32_t ret;
    IoTGpioInit(UART1_GPIO_TX);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(UART1_GPIO_TX, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(UART1_GPIO_RX);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(UART1_GPIO_RX, IOT_IO_FUNC_GPIO_1_UART1_RXD);
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
        .rxBlock = 1,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }

}


void UART2_Init(void)
{
    uint32_t ret;
    IoTGpioInit(UART2_GPIO_TX);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(UART2_GPIO_TX, IOT_IO_FUNC_GPIO_11_UART2_TXD);
    IoTGpioInit(UART2_GPIO_RX);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(UART2_GPIO_RX, IOT_IO_FUNC_GPIO_12_UART2_RXD);
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 9600,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
        .rxBlock = 1,
    };
    ret = IoTUartInit(HI_UART_IDX_2, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }

}

void UART1_Send_Data(unsigned char *data)
{
    if (data == NULL) {
        printf("Error: Data is NULL!\n");
        return;
    }
    IoTUartWrite(HI_UART_IDX_1, data, strlen(data));
}


uint16_t UART1_Read_Data(char *buf , int len)
{
    uint16_t ret;
    ret = IoTUartRead(HI_UART_IDX_1, buf, len);
    return ret;
}

void UART2_Send_Data(unsigned char *data)
{
    if (data == NULL) {
        printf("Error: Data is NULL!\n");
        return;
    }
    IoTUartWrite(HI_UART_IDX_2, data, strlen(data));
}


uint16_t UART2_Read_Data(char *buf , int len)
{
    uint16_t ret;
    ret = IoTUartRead(HI_UART_IDX_2, buf, len);
    return ret;
}
