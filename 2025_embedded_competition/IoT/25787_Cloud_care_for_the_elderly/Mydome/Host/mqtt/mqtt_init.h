#ifndef MQTT_INIT_H
#define MQTT_INIT_H
#include "../Slave2_Sleep/R60ABD1.h"
#include "../Slave1_Anfang/Mq.h"
#define CONFIG_WIFI_SSID "CMCC-Kf4a"       // 要连接的WiFi 热点账号
#define CONFIG_WIFI_PWD "b1398814" // 要连接的WiFi 热点密码
#define SUB_Topic "$sys/GzNsoRO3oJ/lsh/thing/property/post"


typedef struct {
  Mq_data Anfang;
  uint8_t Hr_data;
  uint8_t Br_data;
  uint8_t Body_data;
  Real_time_Sleep_data  Sleep_10min_data;
  Sleep_complete_data   Sleep_com_data;
} Mqtt_pub_data;

int Mqtt_init(void);
int modeValun(void);
int mqtt_publish_int_two(const char *identifier,uint8_t value,const char *identifier2,uint8_t value2);
int mqtt_publish_int(const char *identifier,uint8_t value);
int mqtt_publish_float(const char *identifier,float value);
int mqtt_publish_bool(const char *identifier,int value);
#endif