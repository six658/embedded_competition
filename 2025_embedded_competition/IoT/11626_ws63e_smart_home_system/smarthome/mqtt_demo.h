#ifndef MQTT_DEMO_H
#define MQTT_DEMO_H

typedef enum {
    EN_MSG_PARS = 1,
    EN_MSG_REPORT = 2,
} en_msg_type_t;

typedef struct {
    int msg_type;
    char temp[10];
    char humi[10];
    char CO2[10];
    char light[10];
    char BEEP[6];
    char LED[6];
    char SW1[6];
    char SW2[6];
    char fan[6];
    char *receive_payload;
} MQTT_msg;

#endif