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

/* we use the mqtt to connect to the IoT platform */
/*
 * STEPS:
 * 1, CONNECT TO THE IOT SERVER
 * 2, SUBSCRIBE  THE DEFAULT TOPIC
 * 3, WAIT FOR ANY MESSAGE COMES OR ANY MESSAGE TO SEND
 */

#include <string.h>
#include <securec.h>
#include <hi_task.h>
#include "cmsis_os2.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include "iot_config.h"
#include "iot_log.h"
#include "MQTTClient.h"
#include "iot_main.h"

// this is the configuration head
#define CN_IOT_SERVER    "tcp://121.36.42.100:1883"

#define CONFIG_COMMAND_TIMEOUT    10000L
#define CN_KEEPALIVE_TIME    50
#define CN_CLEANSESSION    1
#define CN_HMAC_PWD_LEN   65 // SHA256 IS 32 BYTES AND END APPEND'\0'
#define CN_EVENT_TIME    "1970000100"
#define CN_CLIENTID_FMT    "%s_0_0_%s" // This is the cient ID format, deviceID_0_0_TIME
#define CN_QUEUE_WAITTIMEOUT    1000
#define CN_QUEUE_MSGNUM    16
#define CN_QUEUE_MSGSIZE    (sizeof(hi_pvoid))

#define CN_TASK_PRIOR    28
#define CN_TASK_STACKSIZE    0X2000
#define CN_TASK_NAME    "IoTMain"

typedef enum {
    EN_IOT_MSG_PUBLISH = 0,
    EN_IOT_MSG_RECV,
}EnIotMsgT;

typedef struct {
    EnIotMsgT type;
    int qos;
    const char *topic;
    const char *payload;
}IoTMsgT;

typedef struct {
    hi_bool  stop;
    hi_u32 conLost;
    hi_u32 queueID;
    hi_u32 iotTaskID;
    FnMsgCallBack msgCallBack;
    MQTTClient_deliveryToken tocken;
}IotAppCbT;

static IotAppCbT g_ioTAppCb;

static const char *g_defaultSubscribeTopic[] = {
    "$oc/devices/"CONFIG_DEVICE_ID"/sys/messages/down",
    "$oc/devices/"CONFIG_DEVICE_ID"/sys/properties/set/#",
    "$oc/devices/"CONFIG_DEVICE_ID"/sys/properties/get/#",
    "$oc/devices/"CONFIG_DEVICE_ID"/sys/shadow/get/response/#",
    "$oc/devices/"CONFIG_DEVICE_ID"/sys/events/down",
    "$oc/devices/"CONFIG_DEVICE_ID"/sys/commands/#"
};

#define CN_TOPIC_SUBSCRIBE_NUM    (sizeof(g_defaultSubscribeTopic) / sizeof(const char *))

static int MsgRcvCallBack(unsigned char *context, char *topic, int topicLen, MQTTClient_message *message)
{// 当平台下发后，自动触发该函数，然后 msg.type = EN_IOT_MSG_RECV 。
    IoTMsgT *msg;
    char *buf;
    hi_u32 bufSize;
    int topicLenght = topicLen;

    if (topicLenght == 0) {
        topicLenght = strlen(topic);
    }
    bufSize = topicLenght + 1  + message->payloadlen + 1 + sizeof(IoTMsgT);
    buf = hi_malloc(0, bufSize);
    if (buf != NULL) {
        msg = (IoTMsgT *)buf;
        buf += sizeof(IoTMsgT);
        bufSize -= sizeof(IoTMsgT);
        msg->qos = message->qos;
        msg->type = EN_IOT_MSG_RECV;
        (void)memcpy_s(buf, bufSize, topic, topicLenght);
        buf[topicLenght] = '\0';
        msg->topic = buf;
        buf += topicLenght + 1;
        bufSize -= (topicLenght + 1);
        (void)memcpy_s(buf, bufSize, message->payload, message->payloadlen);
        buf[message->payloadlen] = '\0';
        msg->payload = buf;
        IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", msg->qos, msg->topic, msg->payload);
        if (IOT_SUCCESS != osMessageQueuePut(g_ioTAppCb.queueID, &msg, 0, CN_QUEUE_WAITTIMEOUT)) {
            IOT_LOG_ERROR("Wrie queue failed\r\n");
            hi_free(0, msg);
        }
    }

    MQTTClient_freeMessage(&message);
    MQTTClient_free(topic);
    return 1;
}

// when the connect lost and this callback will be called
static void ConnLostCallBack(unsigned char *context, char *cause)
{
    IOT_LOG_DEBUG("Connection lost:caused by:%s\r\n", cause == NULL ? "Unknown" : cause);
    return;
}

void IoTMsgProces(IoTMsgT *msg, MQTTClient_message pubmsg, MQTTClient client)
{// 向平台发布或者接收平台下发的命令
    hi_u32 ret;
    for(int i = 0; i < 1; i++) {
        printf("向平台发布或者接收平台下发的命令 向平台发布或者接收平台下发的命令 \n");
    }
    switch (msg->type) {
        case EN_IOT_MSG_PUBLISH:// EN_IOT_MSG_PUBLISH = 0
            pubmsg.payload = (void *)msg->payload;// payload 存储需要发送的具体数据
            pubmsg.payloadlen = (int)strlen(msg->payload);
            pubmsg.qos = msg->qos;
            pubmsg.retained = 0;
            ret = MQTTClient_publishMessage(client, msg->topic, &pubmsg, &g_ioTAppCb.tocken);
            if (ret != MQTTCLIENT_SUCCESS) {
                IOT_LOG_ERROR("MSGSEND:failed\r\n");
            }
            IOT_LOG_DEBUG("MSGSEND:SUCCESS\r\n");
            g_ioTAppCb.tocken++;
            break;
        case EN_IOT_MSG_RECV:// EN_IOT_MSG_RECV = 1
            if (g_ioTAppCb.msgCallBack != NULL) {
                g_ioTAppCb.msgCallBack(msg->qos, msg->topic, msg->payload);// g_ioTAppCb.msgCallBack = DemoMsgRcvCallBack
                // 调用 static void DemoMsgRcvCallBack(int qos, const char *topic, char *payload) 函数，
                // 逐步检索分析云平台下发数据。
                printf("调用 static void DemoMsgRcvCallBack 函数，逐步检索分析云平台下发数据， finish \n");
            }
            break;
        default:
            break;
    }
    return;
}

// use this function to deal all the comming message
static int ProcessQueueMsg(MQTTClient client)
{
    printf("ProcessQueueMsg\r\n");
    hi_u32     ret;
    hi_u32     msgSize;
    IoTMsgT    *msg;
    hi_u32     timeout;
    MQTTClient_message pubmsg = MQTTClient_message_initializer;

    timeout = CN_QUEUE_WAITTIMEOUT;// 1000
// ================================================================= 以下 MQTT 初始化后进入死循环，从打印结果看没问题
    do {
        msg = NULL;
        msgSize = sizeof(hi_pvoid);
        ret = osMessageQueueGet(g_ioTAppCb.queueID, &msg, &msgSize, timeout);// 正常的返回值应该是0。
        // 可能是从全局变量 g_ioTAppCb.queueID 中获取上报属性数值的完整信息并存储在局部变量 msg 中。
        if (ret != MQTTCLIENT_SUCCESS) {// 正常情况下 ret = MQTTCLIENT_SUCCESS = 0
            return HI_ERR_FAILURE;
        }
        if (msg != NULL) {
            IoTMsgProces(msg, pubmsg, client);// 向平台发布或者接收平台下发的命令
            hi_free(0, msg);
        }
        timeout = 0;  // continous to deal the message without wait here

        for(int i = 0; i < 1; i++) {
            printf("开始循环 开始循环 开始循环 开始循环 开始循环 开始循环 开始循环 \n");
        }

    } while (ret == HI_ERR_SUCCESS);// HI_ERR_SUCCESS = 0
// ================================================================= 以上 MQTT 初始化后进入死循环

    for(int i = 0; i < 2; i++) {
        printf("向平台发布或者接收平台下发的命令的循环结束 \n");// 确实没有打印这个东西。
    }

    return;
}

void MqttProcess(MQTTClient client, char *clientID, char *userPwd, MQTTClient_connectOptions connOpts, int subQos[])
{
    int rc = MQTTClient_create(&client, CN_IOT_SERVER, clientID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    // 创建 MQTT 对象并存储在 client 中。
    if (rc != MQTTCLIENT_SUCCESS) {
        IOT_LOG_ERROR("Create Client failed,Please check the parameters--%d\r\n", rc);
        if (userPwd != NULL) {
            hi_free(0, userPwd);
            return;
        }
    }

    rc = MQTTClient_setCallbacks(client, NULL, ConnLostCallBack, MsgRcvCallBack, NULL);
// =================================================================
    // 设置回调函数 MsgRcvCallBack() 。在 MsgRcvCallBack() 中必定有将 msg 设为 EN_IOT_MSG_RECV 。
// =================================================================

    if (rc != MQTTCLIENT_SUCCESS) {
        IOT_LOG_ERROR("Set the callback failed,Please check the callback paras\r\n");
        MQTTClient_destroy(&client);
        return;
    }

    rc = MQTTClient_connect(client, &connOpts);// MQTT 连接
    if (rc != MQTTCLIENT_SUCCESS) {
        IOT_LOG_ERROR("Connect IoT server failed,please check the network and parameters:%d\r\n", rc);
        MQTTClient_destroy(&client);
        return;
    }
    IOT_LOG_DEBUG("Connect success\r\n");

    rc = MQTTClient_subscribeMany(client, CN_TOPIC_SUBSCRIBE_NUM, (char* const*)g_defaultSubscribeTopic,
                                  (int *)&subQos[0]);// 订阅主题。这里订阅指针数组 g_defaultSubscribeTopic 中的6个主题
    if (rc != MQTTCLIENT_SUCCESS) {
        IOT_LOG_ERROR("Subscribe the default topic failed,Please check the parameters\r\n");
        MQTTClient_destroy(&client);
        return;
    }
    IOT_LOG_DEBUG("Subscribe success\r\n");

    while (MQTTClient_isConnected(client)) {
        ProcessQueueMsg(client); // do the job here
        // 
        int ret = ProcessQueueMsg(client); // do the job here
        if (ret == HI_ERR_SUCCESS) {// ProcessQueueMsg() 函数空返回值，不懂
            return;
        }
        MQTTClient_yield(); // make the keepalive done
    }
    
    for (int i = 0; i < 4; i++)
    {
        printf(" 准备 MQTTClient_disconnect \n");// 确实没有打印这个东西。
    }
    
    MQTTClient_disconnect(client, CONFIG_COMMAND_TIMEOUT);
    return;
}

static hi_void MainEntryProcess(hi_void)
{// 创建 MQTTClient 。初始化几个参数：subQos clientID userID userPwd
    int subQos[CN_TOPIC_SUBSCRIBE_NUM] = {1};// 定义向平台发布数据的消息等级，一般都是用 Qos0 
    char *clientID = NULL;// clientID 中包含了 device_id ，还有一些别的参数
    char *userID = NULL;// 就是 device_id
    char *userPwd = NULL;// 主要参数是宏定义 CONFIG_DEVICE_PWD 

    MQTTClient client = NULL;
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    // make the clientID userID userPwd
    clientID = hi_malloc(0, strlen(CN_CLIENTID_FMT) + strlen(CONFIG_DEVICE_ID) + strlen(CN_EVENT_TIME) + 1);
    if (clientID == NULL) {
        return;
    }
    if (snprintf_s(clientID, strlen(CN_CLIENTID_FMT) + strlen(CONFIG_DEVICE_ID) + strlen(CN_EVENT_TIME) +
            CN_QUEUE_MSGNUM, strlen(CN_CLIENTID_FMT) + strlen(CONFIG_DEVICE_ID) + strlen(CN_EVENT_TIME) + 1,
            CN_CLIENTID_FMT, CONFIG_DEVICE_ID, CN_EVENT_TIME) < 0) {
        return;
    }
    userID = CONFIG_DEVICE_ID;
    userPwd = hi_malloc(0, CN_HMAC_PWD_LEN);
    if (userPwd == NULL) {
        hi_free(0, clientID);
        return;
    }
    (void)HmacGeneratePwd((const unsigned char *)CONFIG_DEVICE_PWD, strlen(CONFIG_DEVICE_PWD),
                          (const unsigned char *)CN_EVENT_TIME, strlen(CN_EVENT_TIME),
                          (unsigned char *)userPwd, CN_HMAC_PWD_LEN);

    conn_opts.keepAliveInterval = CN_KEEPALIVE_TIME;
    conn_opts.cleansession = CN_CLEANSESSION;
    conn_opts.username = userID;
    conn_opts.password = userPwd;
    conn_opts.MQTTVersion = MQTTVERSION_3_1_1;
    // wait for the wifi connect ok
    IOT_LOG_DEBUG("IOTSERVER:%s\r\n", CN_IOT_SERVER);
    MqttProcess(client, clientID, userPwd, conn_opts, subQos);
    return;
}

static hi_void *MainEntry(hi_void *arg)
{
    (void)arg;
    printf("进入 MainEntry 线程 \n");
    while (g_ioTAppCb.stop == HI_FALSE) {
        printf("开始 MQTT 初始化 \n");
        MainEntryProcess();
        IOT_LOG_DEBUG("The connection lost and we will try another connect\r\n");
        // hi_sleep(1000*5); /* 延时5*1000ms */ // The precision is 10 ms.
        // hi_sleep(1000*3);// 这里延时越小，好像平台收到数据的间隔越小。但是改为下面的1ms后间隔没有变小。所以这里的延时没啥实际用处。
        hi_sleep(1000*1);// 从终端打印结果可知确实是一直在发送，但是可能平台接收能力有限，所以5s左右更新一次数据。
    }
    return NULL;
}

int IoTMain(void)
{// 在 iot_main.c 中，281。初始化 mqtt 参数并使用 mqtt 连接云平台。然后在一个循环中从全局
// 变量 g_ioTAppCb.queueID 中获取上报属性数值的完整信息并存储在局部变量 msg 中。然后根据 msg 类型进行发布或者接收命令。
    hi_u32 ret;
    hi_task_attr attr = {0};
    g_ioTAppCb.queueID = osMessageQueueNew(CN_QUEUE_MSGNUM, CN_QUEUE_MSGSIZE, NULL);
    attr.stack_size = CN_TASK_STACKSIZE;
    attr.task_prio = CN_TASK_PRIOR;
    attr.task_name = CN_TASK_NAME;
    ret = hi_task_create(&g_ioTAppCb.iotTaskID, &attr, MainEntry, NULL);
    if (ret != HI_ERR_SUCCESS) {
        IOT_LOG_ERROR("Create the Main Entry Failed\r\n");
    }
    printf("Create the Main Entry SUCCESS \n");
    return 0;
}

int IoTSetMsgCallback(FnMsgCallBack msgCallback)// msgCallback = DemoMsgRcvCallBack()
{
    g_ioTAppCb.msgCallBack = msgCallback;
    return 0;
}

int IotSendMsg(int qos, const char *topic, const char *payload)
{
    int rc = -1;
    IoTMsgT *msg;
    char *buf;
    hi_u32 bufSize;

    bufSize = strlen(topic) + 1 + strlen(payload) + 1 + sizeof(IoTMsgT);
    buf = hi_malloc(0, bufSize);
    if (buf != NULL) {
        msg = (IoTMsgT *)buf;
        buf += sizeof(IoTMsgT);
        bufSize -= sizeof(IoTMsgT);
        msg->qos = qos;
// // =================================================================
        msg->type = EN_IOT_MSG_PUBLISH;// 将 msg.type 设为 EN_IOT_MSG_PUBLISH
// // =================================================================
        (void)memcpy_s(buf, bufSize, topic, strlen(topic));
        buf[strlen(topic)] = '\0';
        msg->topic = buf;
        buf += strlen(topic) + 1;
        bufSize -= (strlen(topic) + 1);
        (void)memcpy_s(buf, bufSize, payload, strlen(payload));
        buf[strlen(payload)] = '\0';
        msg->payload = buf;
        IOT_LOG_DEBUG("SNDMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", msg->qos, msg->topic, msg->payload);
        if (osMessageQueuePut(g_ioTAppCb.queueID, &msg, 0, CN_QUEUE_WAITTIMEOUT) != IOT_SUCCESS) {
            // 在 cmsis_liteos2.c 中，1240。可能只是把需要发送的信息 payload （包括服务id，属性名称，属性数值）以及 qos ， topic 
            // 等和上报数据相关的信息都放到了 msg 里面，再统一存储到 g_ioTAppCb.queueID 中。所以只是初始化或者更新，
            // 还没发送。
            IOT_LOG_ERROR("Wrie queue failed\r\n");
            hi_free(0, msg);
            return;
        } else {
            rc = 0;
        }
    }
    return rc;
}