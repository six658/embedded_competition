/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "hal_bsp_uart.h"

void Uart0_Init(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_3);
    // 设置GPIO5的管脚复用关系为UART1_RXD Set the pin reuse relationship of GPIO5 to UART1_ RXD
    IoSetFunc(IOT_IO_NAME_GPIO_3, IOT_IO_FUNC_GPIO_3_UART0_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_4);
    // 设置GPIO6的管脚复用关系为UART1_TXD Set the pin reuse relationship of GPIO5 to UART1_ TXD
    IoSetFunc(IOT_IO_NAME_GPIO_4, IOT_IO_FUNC_GPIO_4_UART0_RXD);
}

void Uart0_Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_0, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart0 Falied Error No : %d\n", ret);
        return;
    }
}

void Uart0_Send_Msg(const char *msg)
{
    IoTUartWrite(HI_UART_IDX_0, msg, strlen(msg));
    printf("[UART0] Send: %s", msg);
}



void Uart1_Init(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_6);
    // 设置GPIO5的管脚复用关系为UART1_RXD Set the pin reuse relationship of GPIO5 to UART1_ RXD
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_5);
    // 设置GPIO6的管脚复用关系为UART1_TXD Set the pin reuse relationship of GPIO5 to UART1_ TXD
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_UART1_RXD);
}

void Uart1_Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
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

void Uart1_Send_Msg(const char *msg)
{
    IoTUartWrite(HI_UART_IDX_1, msg, strlen(msg));
    printf("[UART1] Send: %s", msg);
}

int ec800_send_cmd(const char *cmd, const char *res)
{
    uint32_t timeout = 100;
    uint32_t len;
    char recv_temp[256] = {0};
    IoTUartWrite(HI_UART_IDX_1, cmd, strlen(cmd));
    printf("[AT] Send: %s", cmd);
    len = hi_uart_read_timeout(HI_UART_IDX_1, recv_temp, 256-1, timeout);
    if(len > 0)
    {
        recv_temp[len] = '\0';
        printf("[AT] Response: %s\n", recv_temp);

        if (strstr(recv_temp, res) != NULL) {
            printf("[AT] Matched keyword: \"%s\"\n", res);
            return 1;
        } else {
            printf("[AT] Keyword \"%s\" not found.\n", res);
        }
    }
    return 0;
}

void encode_phone_number(const char *phone, char *bcd_out)
{
    int i, j = 0;
    char temp[20] = {0};

    // 去掉 '+'，保留完整号码
    if (phone[0] == '+') {
        strncpy(temp, phone + 1, sizeof(temp) - 1);  // 跳过 '+' 字符
    } else {
        strncpy(temp, phone, sizeof(temp) - 1);      // 原样处理
    }

    int len = strlen(temp);

    for (i = 0; i < len; i += 2)
    {
        char high = temp[i];
        char low = (i + 1 < len) ? temp[i + 1] : 'F';  // 奇数补 F
        bcd_out[j++] = low;
        bcd_out[j++] = high;
    }

    bcd_out[j] = '\0'; // 字符串结束符
}


void utf8_to_ucs2_hex(const char *utf8, char *ucs2_hex)
{
    const unsigned char *p = (const unsigned char *)utf8;
    uint16_t ucs2;
    char temp[8];
    ucs2_hex[0] = '\0';

    while (*p)
    {
        if (*p < 0x80)
        {
            ucs2 = *p;
            p += 1;
        }
        else if ((*p & 0xE0) == 0xC0)
        {
            ucs2 = ((*p & 0x1F) << 6) | (p[1] & 0x3F);
            p += 2;
        }
        else if ((*p & 0xF0) == 0xE0)
        {
            ucs2 = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
            p += 3;
        }
        else
        {
            p += 1; // 跳过不支持的字符
            continue;
        }
        sprintf(temp, "%04X", ucs2);
        strcat(ucs2_hex, temp);
    }
}


void ec800_send_msg(const char *msg)
{
    IoTUartWrite(HI_UART_IDX_1, msg, strlen(msg));
    printf("[AT] Send: %s\r\n", msg);
}

void ec800_config(void)
{
    while(!ec800_send_cmd("AT\r\n", "OK"))
    {
        osDelay(500);
    }
    while(!ec800_send_cmd("ATE0\r\n", "OK"))
    {
        osDelay(500);
    }
    while(!ec800_send_cmd("AT+CSCS=\"UCS2\"\r\n", "OK"))
    {
        osDelay(500);
    }
    while(!ec800_send_cmd("AT+CMGF=0\r\n", "OK"))
    {
        osDelay(500);
    }
    while(!ec800_send_cmd("AT+CPIN?\r\n", "READY"))
    {
        osDelay(500);
    }
    while(!ec800_send_cmd("AT+CREG?\r\n","+CREG: 0,1"))
    {
        osDelay(500);
    }
    printf("EC800 Init Success\r\n");
}


void build_pdu(const char *phone_number, const char *coord, const char *time, char *pdu_out, int *tpdu_len)
{
    char utf8_msg[256];
    char ucs2_msg[512] = {0};
    char phone_bcd[32] = {0};
    char pdu[1024] = {0};

    // 拼接短信内容
    snprintf(utf8_msg, sizeof(utf8_msg),
             "我需要帮助，定位坐标：\"%s\", 时间：\"%s\"", coord, time);
    // 编码手机号和消息
    encode_phone_number(phone_number, phone_bcd);
    utf8_to_ucs2_hex(utf8_msg, ucs2_msg);

    int msg_len_bytes = strlen(ucs2_msg) / 2;

    // 拼接 PDU（使用默认 SMSC）
    sprintf(pdu,
            "00"           // SMSC 信息长度为 0，使用默认
            "01"           // 首字节，SMS-SUBMIT
            "00"           // TP-MR
            "0D"           // 地址长度 = 13 (11位手机号 + 补F)
            "91"           // 国际格式
            "%s"           // BCD 编码手机号
            "00"           // PID
            "08"           // DCS (UCS2编码)
            "%02X"         // 用户数据长度（字节）
            "%s",          // 用户数据
            phone_bcd, msg_len_bytes, ucs2_msg);

    strcpy(pdu_out, pdu);
    *tpdu_len = strlen(pdu) / 2 - 1; // 减去 SMSC 长度字段字节数
}

void ec800_send_chinese_sms(const char *location_str, const char *time_str, const char *phone_number)
{
    char res[256];
    char pdu[1024];
    uint16_t timeout = 20;
    const char end_flag = 0x1a;
    char at_cmd[32];
    int pdu_len = 0;
    build_pdu(phone_number, location_str, time_str, pdu, &pdu_len);
    sprintf(at_cmd, "AT+CMGS=%d\r\n", pdu_len);

    if(ec800_send_cmd(at_cmd, ">"))
    {
        ec800_send_msg(pdu);
        osDelay(20);
        IoTUartWrite(HI_UART_IDX_1, (uint8_t *)&end_flag, 1);
        while(timeout--)
        {
            int len = IoTUartRead(HI_UART_IDX_1, res, 256 - 1);
            if(len > 0)
            {
                res[len] = '\0';
                if(strstr(res, "+CMGS:") != NULL)
                {
                    printf("Send Message Success\r\n");
                    break;
                }
            }
            osDelay(20);
        }
    }
}

void ec800_init(void)
{
    Uart1_Init();
    Uart1_Config();
    ec800_config();
}