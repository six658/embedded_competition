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
#include <unistd.h>
#include <signal.h>
#include <stdlib.h>
#include <memory.h>
#include "status_code.h"
#include "link_service.h"
#include "link_platform.h"
#include "link_agent.h"
#include "hisignalling.h"
#include <pthread.h>
#define NUM2 2
#define SBuf_LEN 33
#define PBUF_LEN 32
#include <string.h>
#include "audio_test.h"
#include <stdarg.h>
pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t online_mutex = PTHREAD_MUTEX_INITIALIZER;
typedef struct node
{
    char *buffer;
    struct node *nxt;
} node;
node *head = NULL;
int _online_flag = 0;
void set_online_flag(int flag)
{
    pthread_mutex_lock(&online_mutex);
    if (flag != _online_flag)
    {
        if (flag == 1)
        {
            play_sound(operation_succeed);
        }
        else if (flag == 0)
        {
            play_sound(operation_failed);
        }
        else
        {
            printf("Invalid online flag value: %d\n", flag);
            pthread_mutex_unlock(&online_mutex);
            return;
        }
    }
    _online_flag = flag;
    pthread_mutex_unlock(&online_mutex);
}
int online_flag()
{
    pthread_mutex_lock(&online_mutex);
    if (_online_flag == 0)
    {
        pthread_mutex_unlock(&online_mutex);
        return 0; // Online flag is not set, return 0
    }
    else
    {
        pthread_mutex_unlock(&online_mutex);
        return 1; // Online flag is set, return 1
    }
}

void append(const char *src)
{
    node *new_node = (node *)malloc(sizeof(node));
    new_node->buffer = (char *)malloc(strlen(src) + 1);
    strcpy(new_node->buffer, src);
    new_node->nxt = NULL;

    if (head == NULL)
    {
        head = new_node;
    }
    else
    {
        node *current = head;
        while (current->nxt != NULL)
        {
            current = current->nxt;
        }
        current->nxt = new_node;
    }
}

char *pop()
{
    if (head == NULL)
    {
        return NULL;
    }
    node *temp = head;
    char *result = temp->buffer;
    head = head->nxt;
    free(temp);
    return result;
}

const char *g_device_type = "Pegasus:Hi3861";
static sig_atomic_t g_interrupted = 0;
unsigned int hisignallingPackageLen = 0;
char send_buff[SEND_BUFF_LEN] = {0};
unsigned char light_on_off_buff[4] = {0, 2, 0, 3};
unsigned int led_flag = 0;

/*
 * @berf �����źž��
 * @param int sig: �ź�
 *
 * @berf Receive signal handle
 * @param int sig: signal
 */
static void SigIntHandler(int sig)
{
    g_interrupted = 1;
}
void interrupt_handler()
{
    g_interrupted = 1;
    printf("Interrupt signal received\n");
}
/*
 * @berf �ͻ��˻�ȡ������״̬��ֵ
 * @param struct LinkService* ar: �������ṹ
 * @param const char* ���ԣ��ͻ�������
 * @param char* value: �ͻ���ֵ
 * @param int len: �ͻ���ֵ����
 *
 * @berf Client gets server status and value
 * @param struct LinkService* ar: server struct
 * @param const char* property: client property
 * @param char* value: client value
 * @param int len: client value len
 */
static int DoGET(struct LinkService *ar, const char *property, char *value, int len)
{
    SAMPLE_PRT("Receive property: %s(value=%s)\n", property, value);

    if (strcmp(property, "Status") == 0)
    {
    }
    /*
     * ���ȷ������ StatusOk,
     * �����κδ��󣬷��� StatusFailure
     *
     * if Ok return StatusOk,
     * Otherwise, any error, return StatusFailure
     */
    return StatusOk;
}

/*
 * @berf Client ��ʾ����״̬��ֵ
 * @param struct LinkService* ar: �������ṹ
 * @param const char* ���ԣ��ͻ�������
 * @param char* value: �ͻ���ֵ
 * @param int len: �ͻ���ֵ����
 *
 * @berf Client puts property status and value
 * @param struct LinkService* ar: server struct
 * @param const char* property: client property
 * @param char* value: client value
 * @param int len: client value len
 */
static int DoPUT(struct LinkService *ar, const char *property, char *value, int len)
{
    SAMPLE_PRT("Receive property: %s(value=%s)\n", property, value);
    /*
     * ���ȷ������ StatusOk,
     * �����κδ��󣬷��� StatusFailure
     *
     * if Ok return StatusOk,
     * Otherwise, any error, return StatusFailure
     */
    return StatusOk;
}

/*
 * wifi staģʽ�豸������Taurus:Hi3516DV300
 * The device type in wifi sta mode is "Taurus: Hi3516DV300"
 */
static const char *g_wifista_type = "Taurus:Hi3516DV300";
static const char *DoType(struct LinkService *ar)
{
    return g_wifista_type;
}

/*
 * @berf histreaming ������Ϣ
 * @param unsigned char *write_buffer: �������ݻ�����
 *
 * @berf histreaming send message
 * @param unsigned char *write_buffer: send data buff
 */
static unsigned int HistreamingMsgSendSwitch(unsigned char *write_buffer)
{
    SwitchTriggerSendMsg(write_buffer);
    return 0;
}

int HiSteramingServer(void)
{
    if (signal(SIGINT, SigIntHandler) == 0)
    {
        return 0;
    }
    if (signal(SIGKILL, SigIntHandler) == 0)
    {
        return 0;
    }
    if (signal(SIGTERM, SigIntHandler) == 0)
    {
        return 0;
    }
}

char HiStreamingData(char *send_buff)
{
    pthread_mutex_lock(&g_mutex);
    char *result = pop();
    pthread_mutex_unlock(&g_mutex);
    if (result != NULL)
    {
        printf("---%s---\n", result);
        sprintf(send_buff, "%s", result);
        free(result);
        return 0;
    }
    return 1;
}
void append_send_buff(const char *fmt, ...)
{
    if (fmt == NULL)
    {
        return;
    }
    int is_online = online_flag();
    pthread_mutex_lock(&g_mutex);

    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    printf("++%s\n", buf);
    if (is_online == 0)
    {
        while (head != NULL)
        {
            node *temp = head;
            head = head->nxt;
            free(temp->buffer);
            free(temp);
        }
        pthread_mutex_unlock(&g_mutex);
        return;
    }
    append(buf);
    pthread_mutex_unlock(&g_mutex);
}
void init()
{
    pthread_mutex_init(&g_mutex, NULL);
    pthread_mutex_init(&online_mutex, NULL);
    head = NULL;
}
int hiStreamServerEntry(void)
{
    LinkPlatform *link = 0;
    LinkAgent *linkAgent = 0;
    LinkService *doorbell = 0;
    int status = 0;
    system("cd /etc/Wireless && ./wpa_supplicant -i wlan0 -c wpa_supplicant.conf &");
    sleep(3); // wait for wpa_supplicant to start
    system("cd /etc/Wireless && ./busybox ./udhcpc -s ./default.script -b -i wlan0");
    SAMPLE_PRT("Start histreaming server...\n");
    /*
     * ���������
     * Server start
     */
    HiSteramingServer();

    /*
     * ����doorbell
     * Construct doorbell
     */
    doorbell = (LinkService *)malloc(sizeof(LinkService));
    if (!doorbell)
    {
        return -1;
    }

    doorbell->get = DoGET;
    doorbell->modify = DoPUT;
    doorbell->type = DoType;

    link = LinkPlatformGet(); // start histreaming server link platform service
    if (!link)
    {
        LinkPlatformFree(link); // free histreaming server link platform
    }
    link->addLinkService(link, doorbell, HISIGNALLING_MSG_HEADER_LEN); // add histreaming server link service
    link->open(link);
    HiSteramingServer();
    link = LinkPlatformGet();
    if (!link)
    {
        LinkPlatformFree(link);
    }

    linkAgent = LinkAgentGet(link);
    if (!linkAgent)
    {
        LinkAgentFree(linkAgent);
    }

    link->setDebuglevel(link, NUM7); // set histreaming client debug level
    link->open(link);
    SAMPLE_PRT("==========================\n");
    SAMPLE_PRT("==========================\n");
    SAMPLE_PRT("==========================\n");
    SAMPLE_PRT("==========================\n");

    SAMPLE_PRT("LinkPlatform open successfully!\n");
    SAMPLE_PRT("==========================\n");
    SAMPLE_PRT("==========================\n");
    SAMPLE_PRT("==========================\n");
    SAMPLE_PRT("==========================\n");

    while (!g_interrupted)
    {
        QueryResult *qres = linkAgent->query(linkAgent, g_device_type); // start histreaming client agent module
        while (qres == NULL && !g_interrupted)
        {
            set_online_flag(0);
            qres = linkAgent->query(linkAgent, g_device_type); // client Waiting and server connection
        }
        if (qres != 0)
        {
            set_online_flag(1);
            LinkServiceAgent *serviceAgent = qres->at(qres, 0);
            if (serviceAgent != NULL)
            {
                if (HiStreamingData(send_buff) == 1)
                {
                    SAMPLE_PRT("No data to send, waiting...\n");
                    sleep(1);
                    goto next;
                }
                status = serviceAgent->modify(serviceAgent, "status", send_buff, strlen(send_buff));
                printf("Send data: %s\n", send_buff);
                fflush(stdout);
            }
        next:
            if (StatusDeviceOffline == status)
            {
                link->discover(link, g_device_type);
                set_online_flag(0);
            }
            QueryResultFree(qres); // free histreaming agent module
        }
    }
    LinkPlatformFree(link);
    LinkAgentFree(linkAgent);
    printf("Exiting histreaming server...\n");
    pthread_mutex_destroy(&g_mutex);
    pthread_mutex_destroy(&online_mutex);
    while (head != NULL)
    {
        node *temp = head;
        head = head->nxt;
        free(temp->buffer);
        free(temp);
    }
    return 0;
}