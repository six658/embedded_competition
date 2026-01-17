#ifndef MQTT_DEMO_H
#define MQTT_DEMO_H

typedef enum {
    en_msg_pars = 0,//wifi收到的数据，发送到消息队列
    en_msg_report,//由传感器向消息队列发的数据，mqtt发送到云端
} en_msg_type_t;

typedef struct {
    int msg_type;
    char temp[8];//温度数据
    char humi[8];//湿度数据
    char qiti[8];//qiti数据
    char nfc_cmd[8];//nfc命令
    char beep_state[8];//蜂鸣器状态
    char red_led_state[8];//红灯状态
    char green_led_state[8];//绿灯状态
    char yellow_led_state[8];//黄灯状态
    char mq2_data[8];//烟雾数据
    char ble_data[16];//蓝牙数据
    char body_infrared_state[16];//人体红外状态
    char *recive_payload;//mqtt接收内容
} MQTT_MSG;
/*
    传感器需要设置为属性主题，而执行器如果要实现远程控制，则要设置为属性和服务两种主题。
*/
#endif