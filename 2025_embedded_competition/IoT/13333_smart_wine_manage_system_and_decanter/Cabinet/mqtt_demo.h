#ifndef MQTT_DEMO_H
#define MQTT_DEMO_H

typedef enum {
    EN_MSG_PARS = 1,    //云端下发命令
    EN_MSG_REPORT = 2,  //设备端上报命令
} en_msg_type_t;

typedef struct {
    int msg_type;   //区分消息用途
    char temp[10];
    char humi[10];
    char *receive_payload;  //JSON格式的云端命令
} MQTT_msg;

#endif