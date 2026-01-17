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
#include "GB2312.h"
#include "CRC_XMODEM.h"
#include "app_demo_iot.h"

#define UART_BUFF_SIZE 100
#define U_SLEEP_TIME   100000


void Uart1GpioInit(void)
{
     IoTGpioInit(IOT_IO_NAME_GPIO_6);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    //IoSetPull(IOT_IO_NAME_GPIO_0,IOT_IO_PULL_UP);
     
     IoTGpioInit(IOT_IO_NAME_GPIO_5);
     IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_UART1_RXD);
    
}
void Uart1Config(uint16_t rate)
{
   uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = rate,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }
}
void Uart1Init(uint16_t rate)
{
    Uart1GpioInit();
    Uart1Config(rate);
}
void Uart2GpioInit(void)
{
    IoTGpioInit(11);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(11, IOT_IO_FUNC_GPIO_11_UART2_TXD);
    IoTGpioInit(12);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(12, IOT_IO_FUNC_GPIO_12_UART2_RXD);
}

void Uart2Config(uint16_t rate)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = rate,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_2, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart2 Falied Error No : %d\n", ret);
        return;
    }
}
void Uart2Init(uint16_t rate)
{
    Uart2GpioInit();
    Uart2Config(rate);
}
void UartTask_ph(uint16_t *ph_num,uint16_t *average_ph)
{
    unsigned char PH_buff[3][8] = {
    {0x01,0x03,0x00,0x06,0x00,0x01,0x64,0x0b},
    {0x02,0x03,0x00,0x06,0x00,0x01,0x64,0x38},
    {0x03,0x03,0x00,0x06,0x00,0x01,0x65,0xe9},
    };
    uint32_t count = 0;
    uint32_t len = 0;
    uint8_t i=0;
    *average_ph=0;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    for(i=0;i<3;i++){
    IoTUartWrite(HI_UART_IDX_2, (unsigned char*)PH_buff[i], 8);
        len=0;
        while(len==0){
        len = IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE);
        if (len > 0) {
            // 把接收到的数据打印出来 Print the received data
           printf("Uart Read Data ph is: [ %d ] %x \r\n", count, uartReadBuff[0]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[1]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[2]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[3]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[4]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[5]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[6]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[7]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[8]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[9]);
        }
        count++;}
     ph_num[i]=uartReadBuff[3]*256+uartReadBuff[4];
     *average_ph=*average_ph+ph_num[i];
    printf("ph_num[%d]=%d\n",i,ph_num[i]);
    }
    *average_ph=(*average_ph)/3;
    }
void UartTask_tem_humid(uint16_t *humides,uint16_t *atomes,uint16_t *average_humides,uint16_t *average_atomes)
{
     unsigned char atom_humid_buff[3][8] =
    {
    {0x01,0x03,0x00,0x12,0x00,0x02,0x64,0x0e},
    {0x02,0x03,0x00,0x12,0x00,0x02,0x64,0x3D},
    {0x03,0x03,0x00,0x12,0x00,0x02,0x65,0xEC},
    };
    uint32_t count = 0;
    uint32_t len = 0;
    uint8_t i=0;
   * average_humides=0;
   * average_atomes=0;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    for(i=0;i<3;i++)
    {
        uint8_t ret=IoTUartWrite(HI_UART_IDX_2, (unsigned char*)atom_humid_buff[i], 8);
        len=0;
        while(len==0){
        len = IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE);
        if (len > 0) {
            // 把接收到的数据打印出来 Print the received data
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[0]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[1]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[2]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[3]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[4]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[5]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[6]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[7]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[8]);
            printf("Uart Read Data is: [ %d ] %x \r\n", count, uartReadBuff[9]);
        }
        count++;}
        humides[i]=uartReadBuff[3]*256+uartReadBuff[4];
         atomes[i]=uartReadBuff[5]*256+uartReadBuff[6];
         *average_atomes=*average_atomes+atomes[i];
         *average_humides=*average_humides+humides[i];
    printf("humid[%d]=%d\n",i,humides[i]);
    printf("atomes[%d]=%d\n",i,atomes[i]);
    }
    *average_atomes=(*average_atomes)/3;
    *average_humides=(*average_humides)/3;
}
uint8_t DEC_calculate(uint16_t*four,uint16_t*three,uint16_t* two,uint16_t* one,uint16_t* decimal,uint16_t x)
{
   *decimal=(x%1)*10;
   *one=(x%10)/1;
   *two=(x%100)/10;
   *three=(x%1000)/100;
   *four=(x%10000)/1000;
   return (x%100000)/10000;
}

void screen_read(uint16_t Tem,uint16_t Hum,uint16_t co2,uint16_t Light,uint16_t atomes,uint16_t humides,uint16_t ph_num)
{
   unsigned char proofread_atmosphere[]={0xAA,0xA0,0x00,0x31,0x9B,0xEE,0xE4,0x1B,0x11,0xEE};
   unsigned char proofread_soil[]={0xAA,0xA0,0x01,0x30,0xB8,0xFE,0xE4,0x1B,0x11,0xEE};
   unsigned char proofread_light[]={0xAA,0xA0,0x02,0x30,0xED,0xAD,0xE4,0x1B,0x11,0xEE};
   unsigned char send_atmophere_Tem[]={0xAA,0x90,0x00,0x33,0x33,0x2e,0x33,0x4D,0x38,0xE4,0x1B,0x11,0xEE};
   uint16_t value[7]={Tem,Hum,co2,Light,atomes,humides,ph_num};
   unsigned char crc_calculate[6]={0x90,0,};
   unsigned char uartRead_Buff[UART_BUFF_SIZE] = {0,};
   uint32_t count = 0;
   uint32_t len = 0;
   uint16_t i = 0;
   uint16_t proofread_bit = 0;
   len=0;
   uint16_t decimal;
   uint16_t one;
   uint16_t two;
   uint16_t three;
   uint16_t four;
   uint16_t five;
   for(len=0;len<7;len++)
   {
    five=DEC_calculate(&four,&three,&two,&one,&decimal,value[len]);
    send_atmophere_Tem[2]=len;
       send_atmophere_Tem[3]=GB2312[three];
       send_atmophere_Tem[4]=GB2312[two];
       send_atmophere_Tem[5]=0x2e;
       send_atmophere_Tem[6]=GB2312[one];
    if(len==2)
    {
       send_atmophere_Tem[3]=GB2312[three];
       send_atmophere_Tem[4]=0x2e;
       send_atmophere_Tem[5]=GB2312[two];
       send_atmophere_Tem[6]=GB2312[one];
    }
    if(len==3)
    {
        send_atmophere_Tem[3]=GB2312[four];
        send_atmophere_Tem[4]=GB2312[three];
        send_atmophere_Tem[5]=GB2312[two];
        send_atmophere_Tem[6]=GB2312[one];
    }
    if(len==4)
    {
        send_atmophere_Tem[3]=GB2312[three];
        send_atmophere_Tem[4]=GB2312[two];
        send_atmophere_Tem[5]=0x2e;
        send_atmophere_Tem[6]=GB2312[one];
    }
    if(len==5)
    {
        send_atmophere_Tem[3]=GB2312[three];
        send_atmophere_Tem[4]=GB2312[two];
        send_atmophere_Tem[5]=0x2e;
        send_atmophere_Tem[6]=GB2312[one];
    }
    if(len==6)
    {
        send_atmophere_Tem[3]=GB2312[three];
        send_atmophere_Tem[4]=0x2e;
        send_atmophere_Tem[5]=GB2312[two];
        send_atmophere_Tem[6]=GB2312[one];
    }
        for(i=1;i<7;i++)
        {
           crc_calculate[i-1]=send_atmophere_Tem[i];
           uint16_t t= do_crc_table(crc_calculate,6);
        send_atmophere_Tem[7]=t/256;
        send_atmophere_Tem[8]=t%256;
       }
       IoTUartWrite(HI_UART_IDX_1, (unsigned char*)send_atmophere_Tem,13);
       osDelay(20);
  } }


