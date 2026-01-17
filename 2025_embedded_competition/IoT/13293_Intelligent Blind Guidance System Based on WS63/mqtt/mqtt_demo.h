#ifndef MQTT_DEMO_H
#define MQTT_DEMO_H

#define QOS 1

#define TIMEOUT 10000L
#define MSG_MAX_LEN 28
#define MSG_QUEUE_SIZE 64

typedef enum {
    EN_MSG_PARS = 1,
    EN_MSG_REPORT = 2,
} en_msg_type_t;

typedef struct {
    int msg_type;
    char *receive_payload;
    char temp[10];
    char humi[10];
} MQTT_msg;

int mqtt_task(void);
void environment_task(void);

#endif