#ifndef __MQTT_CLIENT_H__
#define __MQTT_CLIENT_H__

// Enable or disable SSL/TLS connection (1 for SSL/TLS, 0 for TCP)
#include "MQTTClient.h"
#define USE_SSL 0

#if USE_SSL
#define ADDRESS "3700889320.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#else
#define ADDRESS "3700889320.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#endif

#define USERNAME    "683df0ca32771f177b3e1e68_dev1"
#define PASSWORD    "c5e469df003ed05c5d3a33f4ad9164417d91adc6bf17ffd64a1f2d3f46be65b1"
#define CLIENTID    "683df0ca32771f177b3e1e68_dev1_0_0_2025062610"
#define QOS         0
#define TOPIC       "testM2M/#"
#define TIMEOUT     10000L

void publish(MQTTClient client, char *topic, char *payload);
void mqtt_client_deinit(void);
void mqtt_client_connect(void);
void mqtt_client_init(void);
typedef struct {
    char* medicationName;
    int periodUnit; // 1 for day, 7 for week
    int periodValue1;
    int periodValue2;
    int takeDate;   // YYYYMMDD format
} MedicationInfo;
//MedicationInfo *Info_Mess;
int parseMedicationJson(const char* message, MedicationInfo* info);
void set_box_time(void);
void get_time(void);
void get_time_ (void);
#endif
