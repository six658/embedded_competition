#include "NBIOT.h"
#include <string.h>
#include "stdio.h"
#include "soc_osal.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "pinctrl.h"
#include "uart.h"
#include "watchdog.h"
#include "watchdog.h"

unsigned char sbs[] = "dev1";
unsigned char cps[] = "6G9UyVu3m1";
unsigned char keys[] = "version=2018-10-31&res=products%2F6G9UyVu3m1%2Fdevices%2Fdev1&et=999998679981491288&method=md5&sign=nIjHVmT6WIkG7mdET63nkw%3D%3D";
unsigned char MQTTSUBA[] = "$sys/6G9UyVu3m1/dev1/thing/property/post/reply";
unsigned char MQTTSUBB[] = "$sys/6G9UyVu3m1/dev1/thing/property/set";
unsigned char MQTTPUB[] = "$sys/6G9UyVu3m1/dev1/thing/property/post";

char NBIOT_USART_Buff[1024];
unsigned char NBIOT_USART_Len = 0;

static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = NBIOT_USART_Buff,
    .rx_buffer_size = 1024};

// UART 接收回调函数
static void UART_RxCallback(const void *data, uint16_t len, bool error)
{
    if (error)
    {
        osal_printk("[NBIOT] UART error detected\n");
        return;
    }

    if (!data || len == 0)
        return;

    // 计算可用空间
    uint16_t space_left = sizeof(NBIOT_USART_Buff) - NBIOT_USART_Len - 1;
    if (len > space_left)
    {
        osal_printk("[NBIOT] Buffer overflow! Discarding %d bytes\n", len - space_left);
        len = space_left;
    }

    if (len > 0)
    {
        memcpy(NBIOT_USART_Buff + NBIOT_USART_Len, data, len);
        NBIOT_USART_Len += len;
        NBIOT_USART_Buff[NBIOT_USART_Len] = '\0'; // 确保字符串终止
    }
}

void NBIOT_Serial_Init(void)
{
    // 配置UART1引脚
    uapi_pin_set_mode(15, 1); // GPIO15作为UART1_TX
    uapi_pin_set_mode(16, 1); // GPIO16作为UART1_RX

    uart_attr_t attr = {
        .baud_rate = 9600,
        .data_bits = 3,
        .stop_bits = 1,
        .parity = 0};

    uart_pin_config_t pin_config = {
        .tx_pin = 15, // GPIO15
        .rx_pin = 16, // GPIO16
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE};

    // 初始化UART1 (总线ID=1)
    uapi_uart_deinit(UART_BUS_1);
    uapi_uart_init(UART_BUS_1, &pin_config, &attr, NULL, &g_app_uart_buffer_config);

    // 注册接收回调 - 每个字节触发一次
    uapi_uart_register_rx_callback(UART_BUS_1,
                                   UART_RX_CONDITION_FULL_OR_IDLE,
                                   1,
                                   UART_RxCallback);
}

/**
 * @brief 发送一个字节的数据到串口
 * @param Byte 待发送的字节
 */
void NBIOT_Serial_SendByte(unsigned char Byte)
{
    uapi_uart_write(UART_BUS_1, &Byte, 1, 50); // 50ms超时
}

/**
 * @brief 发送一个字符串到串口
 * @param String 待发送的字符串
 */
void NBIOT_Serial_SendString(char *String)
{
    size_t len = strlen(String);
    if (len > 0)
    {
        uapi_uart_write(UART_BUS_1, (uint8_t *)String, len, len * 2); // 按每字符2ms计算超时
    }
}

/**
 * @brief 清空串口接收缓冲区
 */
void NBIOT_USART_Data_Memset(void)
{
    memset(NBIOT_USART_Buff, 0, sizeof(NBIOT_USART_Buff));
    NBIOT_USART_Len = 0;
}

/**
 * @brief 判断主字符串中是否包含子字符串
 * @param main_string 主字符串
 * @param substring 子字符串
 * @return int 如果包含子字符串返回1，否则返回0
 */
int Contains_substring(const char *main_string, const char *substring)
{
    return (strstr(main_string, substring) != NULL) ? 1 : 0;
}

/**
 * @brief 向NBIOT发送指令并等待响应
 * @param str 要发送的指令
 * @param res 期望的响应
 * @param Dms 等待时间（毫秒）
 * @return int 执行结果，始终返回0
 */
int NBIOT_Cmd(const char *str, const char *res, unsigned int timeout_ms)
{
    char strA[200];
    while (0 == Contains_substring(NBIOT_USART_Buff, res))
    {
        osal_printk(NBIOT_USART_Buff);
        NBIOT_USART_Data_Memset();
        sprintf(strA, "%s\r\n", str);
        NBIOT_Serial_SendString(strA);
        osDelay(timeout_ms);
    }
    osal_printk(NBIOT_USART_Buff);
    NBIOT_USART_Data_Memset();
    osDelay(10);
    return 0;
}

int NBIOT_QMTCONN_Cmd(unsigned char *sb, unsigned char *cp, unsigned char *key, unsigned int Dms)
{
    char str[300];
    while (0 == Contains_substring(NBIOT_USART_Buff, "OK"))
    {
        osal_printk(NBIOT_USART_Buff);
        NBIOT_USART_Data_Memset();
        // sprintf(str, "AT+QMTCONN=0,\"%s\",\"%s\",\"%s\"\r\n", sb, cp, key);
        NBIOT_Serial_SendString("AT+QMTCONN=0,\"dev1\",\"6G9UyVu3m1\",\"version=2018-10-31&res=products%2F6G9UyVu3m1%2Fdevices%2Fdev1&et=999998679981491288&method=md5&sign=nIjHVmT6WIkG7mdET63nkw%3D%3D\"\r\n");
        // NBIOT_Serial_SendString(str);
        osDelay(Dms);
    }
    osal_printk(NBIOT_USART_Buff);
    NBIOT_USART_Data_Memset();
    osDelay(10);
    return 0;
}

/**
 * @brief 订阅MQTT主题并等待响应
 * @param dz 主题地址
 * @param Dms 等待时间（毫秒）
 * @return int 执行结果，始终返回0
 */
int NBIOT_QMTSUB_Cmd(unsigned char *dz, unsigned int Dms)
{
    char str[250];
    while (0 == Contains_substring(NBIOT_USART_Buff, "OK"))
    {
        osal_printk(NBIOT_USART_Buff);
        NBIOT_USART_Data_Memset();
        sprintf(str, "AT+QMTSUB=0,1,\"%s\",0\r\n", dz);
        NBIOT_Serial_SendString(str);
        osDelay(Dms);
    }
    osal_printk(NBIOT_USART_Buff);
    NBIOT_USART_Data_Memset();
    osDelay(10);
    return 0;
}

int NBIOT_QMTCLOSE_Cmd(unsigned int Dms)
{
    while (0 == Contains_substring(NBIOT_USART_Buff, "OK"))
    {
        NBIOT_USART_Data_Memset();
        NBIOT_Serial_SendString("AT+QMTCLOSE=0\r\n");
        osDelay(Dms);
    }
    osal_printk(NBIOT_USART_Buff);
    NBIOT_USART_Data_Memset();
    osDelay(10);
    return 0;
}

/**
 * @brief 初始化NBIOT模块
 * @return char 初始化结果，始终返回0
 */
char NBIOT_Init(void)
{
    NBIOT_Cmd("AT", "OK", 100);

    NBIOT_Cmd("AT+CIMI", "OK", 100);

    NBIOT_Cmd("AT+CSQ", "OK", 100);

    NBIOT_Cmd("AT+CGPADDR", "OK", 100);

    NBIOT_Cmd("AT+QMTCFG=\"version\",0,4", "OK", 100);

    NBIOT_Cmd("AT+QMTOPEN=0,\"mqtts.heclouds.com\",1883", "OK", 100);

    NBIOT_QMTCONN_Cmd(sbs, cps, keys, 100);

    NBIOT_QMTSUB_Cmd(MQTTSUBA, 100);

    NBIOT_QMTSUB_Cmd(MQTTSUBB, 100);

    return 0;
}

/**
 * @brief 检查接收到的数据中是否包含特定的设备和属性
 * @param res1 设备名或关键字
 * @param res2 属性值
 * @return int 如果接收到的数据中包含指定的设备和属性，则返回1，否则返回0
 */
int NBIOT_Get(const char *res1, const char *res2)
{
    if (1 == Contains_substring(NBIOT_USART_Buff, res1))
    {
        if (1 == Contains_substring(NBIOT_USART_Buff, res2))
        {
            return 1;
        }
    }
    return 0;
}

/**
 * @brief 发送包含浮点数的JSON数据到MQTT主题
 * @param id 消息ID
 * @param name 属性名
 * @param value 属性值
 * @param Dms 等待时间（毫秒）
 */
void NBIOT_OneJson_Float_Send(unsigned int id, char *name, float value)
{
    char strA[300];
    char strB[300];
    NBIOT_USART_Data_Memset();

    sprintf(strA, "AT+QMTPUB=0,0,0,0,\"%s\"\r\n", MQTTPUB);
    NBIOT_Serial_SendString(strA);
    osal_printk(NBIOT_USART_Buff);
    osDelay(100);

    sprintf(strB, "{\"id\":\"%d\",\"params\":{\"%s\":{\"value\":%.1f}}}\r\n", id, name, value);
    NBIOT_Serial_SendString(strB);
    osal_printk(NBIOT_USART_Buff);
    osDelay(100);

    NBIOT_Serial_SendString("\x1A\r\n");
    osal_printk(NBIOT_USART_Buff);
    osDelay(100);

    NBIOT_USART_Data_Memset();
    osDelay(10);
}

/**
 * @brief 发送包含无符号整数的JSON数据到MQTT主题
 * @param id 消息ID
 * @param name 属性名
 * @param value 属性值
 * @param Dms 等待时间（毫秒）
 */
void NBIOT_OneJson_UInt_Send(unsigned int id, char *name, unsigned int value)
{
    char strA[300];
    char strB[300];
    NBIOT_USART_Data_Memset();

    sprintf(strA, "AT+QMTPUB=0,0,0,0,\"%s\"\r\n", MQTTPUB);
    NBIOT_Serial_SendString(strA);
    osal_printk(NBIOT_USART_Buff);
    osDelay(100);

    sprintf(strB, "{\"id\":\"%d\",\"params\":{\"%s\":{\"value\":%d}}}\r\n", id, name, value);
    NBIOT_Serial_SendString(strB);
    osal_printk(NBIOT_USART_Buff);
    osDelay(100);

    NBIOT_Serial_SendString("\x1A\r\n");
    osal_printk(NBIOT_USART_Buff);
    osDelay(100);

    NBIOT_USART_Data_Memset();
    osDelay(10);
}
