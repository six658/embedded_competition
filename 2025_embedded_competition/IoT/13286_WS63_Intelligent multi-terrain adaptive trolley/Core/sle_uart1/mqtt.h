#ifndef MQTT_H
#define MQTT_H

#include <stdint.h>
#include "errcode.h"
#include "MQTTClient.h" 
#include "MQTTClientPersistence.h" 



#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif /* __cplusplus */
#endif /* __cplusplus */

#define ADDRESS     "aa29b25062.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#define USERNAME    "685e17b3d582f200183589d3_dev1"
#define PASSWORD    "5c2fbea406c762a0028dec8fc9382338e074abfd18b7a2a69578324f15bebef1"
#define CLIENTID    "685e17b3d582f200183589d3_dev1_0_0_2025062707"


/*mqtt初始化*/
int mqtt_init(void);
void publish(MQTTClient client, char *topic, char *payload);
int on_message(void *context, char *topicName, int topicLen, MQTTClient_message *message);

#ifdef __cplusplus
#if __cplusplus
}
#endif  /* __cplusplus */
#endif  /* __cplusplus */
#endif