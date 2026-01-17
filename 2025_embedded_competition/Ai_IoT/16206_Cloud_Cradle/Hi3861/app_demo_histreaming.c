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

#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <hi_pwm.h>
#include <hi_time.h>
/* Link Header Files */
#include <link_service.h>
#include <link_platform.h>
#include <hi_io.h>
#include <hi_early_debug.h>
#include <hi_gpio.h>
#include <hi_types_base.h>
#include <hi_stdlib.h>
#include <hi_task.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio_ex.h"
#include "global_variable.h"
#include "app_demo_histreaming.h"
#include "link_agent.h"
#define HISTREAMING_DEMO_TASK_STAK_SIZE (1024 * 8)
#define HISTREAMING_DEMO_TASK_PRIORITY 25
#define REV_BUFF_LEN 512

char rev_buff[512] = {0};
unsigned char hex_buff[512] = {0};
unsigned int hex_len = 0;

UartDefConfig uartDefConfig = {0};

int SetUartRecvFlag(UartRecvDef def)
{
    if (def == UART_RECV_TRUE)
    {
        uartDefConfig.g_uartReceiveFlag = HI_TRUE;
    }
    else
    {
        uartDefConfig.g_uartReceiveFlag = HI_FALSE;
    }

    return uartDefConfig.g_uartReceiveFlag;
}

int GetUartConfig(UartDefType type)
{
    int receive = 0;

    switch (type)
    {
    case UART_RECEIVE_FLAG:
        receive = uartDefConfig.g_uartReceiveFlag;
        break;
    case UART_RECVIVE_LEN:
        receive = uartDefConfig.g_uartLen;
        break;
    default:
        break;
    }
    return receive;
}

void ResetUartReceiveMsg(void)
{
    (void)memset_s(uartDefConfig.g_receiveUartBuff, sizeof(uartDefConfig.g_receiveUartBuff),
                   0x0, sizeof(uartDefConfig.g_receiveUartBuff));
}

unsigned char *GetUartReceiveMsg(void)
{
    return uartDefConfig.g_receiveUartBuff;
}

int StringToHex(char *str, unsigned char *out, unsigned int *outlen)
{
    char *p = str;
    char high = 0, low = 0;
    int tmplen = strlen(p), cnt = 0;
    tmplen = strlen(p);
    while (cnt < (tmplen / HIGH_NUM))
    {
        high = ((*p > HIGH_ASCII) && ((*p <= 'F') || (*p <= 'f'))) ? *p - HIGH_NUM2 - HIGH_NUM3 : *p - HIGH_NUM2;
        low = (*(++p) > HIGH_ASCII && ((*p <= 'F') || (*p <= 'f'))) ? *(p)-HIGH_NUM2 - HIGH_NUM3 : *(p)-HIGH_NUM2;
        out[cnt] = (((high & 0x0f) << HIGH_NUM4) | (low & 0x0f));
        p++;
        cnt++;
    }
    if (tmplen % HIGH_NUM != 0)
    {
        out[cnt] = ((*p > HIGH_ASCII) && ((*p <= 'F') || (*p <= 'f'))) ? *p - HIGH_NUM2 - HIGH_NUM3 : *p - HIGH_NUM2;
    }
    if (outlen != NULL)
    {
        *outlen = tmplen / HIGH_NUM + tmplen % HIGH_NUM;
    }
    return tmplen / HIGH_NUM + tmplen % HIGH_NUM;
}

/**
 * @berf The device side sends the characteristic value to the app side
 * @param struct LinkService* ar: histreaming LinkServer structural morphology
 * @param const char* property: characteristic value
 * @param char* value: send value to apps
 * @param int len: send value length
 */
static int GetStatusValue(struct LinkService *ar, const char *property, char *value, int len)
{
    printf("GetStatusValue property: %s, value: %s, len: %d\n", property, value, len);
    (void)(ar);
    if (strcmp(property, "Status") == 0)
    {
    }
    /*
     * if Ok return 0,
     * Otherwise, any error, return StatusFailure
     */
    return 0;
}
static int lastAdults = -1;
static int lastChildren = -1;
static int firstDataReceived = 0;

void handleReceivedData(const char *data)
{
    if (data == NULL)
    {
        return;
    }
    printf("Received data: %s\n", data);
    if (strncmp(data, "adults:", strlen("adults:")) == 0)
    {
        int adults = 0;
        int children = 0;
        if (sscanf(data, "adults:%d,children:%d", &adults, &children))
        {
            printf("Current count: %d adults, %d children\n", adults, children);

            // 如果是第一次接收数据，直接更新
            if (!firstDataReceived)
            {
                printf("First data received, updating directly\n");
                osMutexAcquire(peopleReadMutex, osWaitForever);
                g_adults = adults;
                g_children = children;
                osMutexRelease(peopleReadMutex);
                lastAdults = adults;
                lastChildren = children;
                firstDataReceived = 1;
                return;
            }

            // 检查是否与上次数据相同
            if (adults == lastAdults && children == lastChildren)
            {
                printf("Data consistent for two consecutive times, updating values\n");
                osMutexAcquire(peopleReadMutex, osWaitForever);
                g_adults = adults;
                g_children = children;
                osMutexRelease(peopleReadMutex);
            }
            else
            {
                printf("Data changed, waiting for confirmation (last: %d,%d)\n", lastAdults, lastChildren);
            }

            // 更新上次数据记录
            lastAdults = adults;
            lastChildren = children;
        }
        else
        {
            printf("Invalid adults count format: %s\n", data + strlen("adults:"));
        }
    }
    else if (strncmp(data, "error:", strlen("error:")) == 0)
    {
        printf("[ERROR]%s\n", data + strlen("error:"));
    }
    else
    {
        printf("Unknown command: %s\n", data);
    }
}
static int ModifyStatus(struct LinkService *ar, const char *property, char *value, int len)
{
    (void)(ar);
    // printf("Receive property: %s(value=%s, [%d])\n", property, value, len);
    if (property == NULL || value == NULL)
    {
        return -1;
    }
    if (memcpy_s(rev_buff, REV_BUFF_LEN, value, len) != 0)
    {
        return 0;
    }
    /* modify status property */
    /* colorful light module */
    handleReceivedData(rev_buff);
    uartDefConfig.g_uartLen = hex_len;
    (void)memcpy_s(uartDefConfig.g_receiveUartBuff, uartDefConfig.g_uartLen, hex_buff, uartDefConfig.g_uartLen);
    (void)SetUartRecvFlag(UART_RECV_TRUE);
    /*
     * if Ok return 0,
     * Otherwise, any error, return StatusFailure
     */
    return 0;
}

/*
 * It is a Wifi IoT device
 */
char g_wifiStaType[32] = "Pegasus:Hi3861";
static const char *GetDeviceType(const struct LinkService *ar)
{
    (void)(ar);

    return g_wifiStaType;
}

static void *g_linkPlatform = NULL;

void *HistreamingOpen(void)
{
    LinkService *wifiIot = 0;
    LinkPlatform *link = 0;

    wifiIot = (LinkService *)malloc(sizeof(LinkService));
    if (!wifiIot)
    {
        printf("malloc wifiIot failure\n");
        return NULL;
    }
    wifiIot->get = GetStatusValue;
    wifiIot->modify = ModifyStatus;
    wifiIot->type = GetDeviceType;

    link = LinkPlatformGet();
    if (!link)
    {
        printf("get link failure\n");
    }

    if (link->addLinkService(link, wifiIot, 1) != 0)
    {
        HistreamingClose(link);
        return NULL;
    }
    if (link->open(link) != 0)
    {
        HistreamingClose(link);
        return NULL;
    }
    /* cache link ptr */
    g_linkPlatform = (void *)(link);
    hi_free(0, wifiIot);
    return (void *)link;
}

void HistreamingClose(const char *link)
{
    LinkPlatform *linkPlatform = (LinkPlatform *)(link);
    if (!linkPlatform)
    {
        return;
    }

    linkPlatform->close(linkPlatform);

    if (linkPlatform != NULL)
    {
        LinkPlatformFree(linkPlatform);
    }
}
