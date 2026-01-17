

#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H

#include <stdint.h>
#include <stdbool.h>
#include "errcode.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif 
#endif 


#define SERVER_IP_ADDR "4c25a94a31.st1.iotda-device.cn-south-1.myhuaweicloud.com" 
#define SERVER_IP_PORT 1883                                                       
#define CLIENT_ID "67f91a7e0e587e22930c96ed_dev1_0_0_2025052800"                 


#define MQTT_CMDTOPIC_SUB "$oc/devices/67f91a7e0e587e22930c96ed_dev1/sys/commands/set/#" 
#define MQTT_DATATOPIC_PUB "$oc/devices/67f91a7e0e587e22930c96ed_dev1/sys/properties/report" 
#define MQTT_CLIENT_RESPONSE "$oc/devices/67f91a7e0e587e22930c96ed_dev1/sys/commands/response/request_id=%s" 


#define DATA_SEVER_NAME "SENSOR"  
#define DATA_HEART_RATE "heart_rate"     
#define DATA_SPO2 "spo2"                 
#define DATA_SYSTOLIC "systolic"         
#define DATA_DIASTOLIC "diastolic"       


#define KEEP_ALIVE_INTERVAL 60 
#define DELAY_TIME_MS 200


errcode_t mqtt_client_init(void);


bool mqtt_client_is_connected(void);


errcode_t mqtt_publish_health_data(uint8_t heart_rate, uint8_t spo2, uint8_t systolic, uint8_t diastolic, uint8_t fall_state);

#ifdef __cplusplus
#if __cplusplus
}
#endif 
#endif 

#endif  