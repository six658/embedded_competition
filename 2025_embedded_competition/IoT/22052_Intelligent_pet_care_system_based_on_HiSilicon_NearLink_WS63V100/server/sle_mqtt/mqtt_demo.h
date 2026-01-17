#ifndef MQTT_DEMO_H
#define MQTT_DEMO_H

typedef enum
{
    en_msg_pars = 0,
    en_msg_report,
} en_msg_type_t;

typedef struct
{
    int msg_type;
    char temp[10];
    char humi[10];
    char *recive_payload;
} MQTT_MSG;

#include <stdint.h>
#include "MQTTClient.h"

#define CONFIG_WIFI_SSID ""
#define CONFIG_WIFI_PWD ""

extern unsigned long g_msg_queue;

#define MSG_MAX_LEN 28
#define MSG_QUEUE_SIZE 32

int mqtt_connect(void);
int mqtt_subscribe(const char *topic);
int mqtt_publish(const char *topic, MQTT_MSG *report_msg);
void mqtt_recive(void);
int mqtt_task(void);
void mqtt_sample_entry(void);
#endif