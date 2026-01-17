#ifndef MQTT_DEMO_H
#define MQTT_DEMO_H

#include "MQTTClient.h"

typedef enum {
    EN_MSG_PARS = 1,
    EN_MSG_REPORT = 2,
} en_msg_type_t;

#pragma pack(push, 1)
typedef struct {
    int msg_type;
    char ph[10];
    char turbidity[10];
    char gpsdata[100];
    char *receive_payload;
} MQTT_msg;
#pragma pack(pop)

void delivered(void *context, MQTTClient_deliveryToken dt);
int msgArrved(void *context, char *topic_name, int topic_len, MQTTClient_message *message);
void connlost(void *context, char *cause);
int mqtt_subscribe(const char *topic);
int mqtt_publish(const char *topic, MQTT_msg *report_msg);
int mqtt_connect(void);

#endif
