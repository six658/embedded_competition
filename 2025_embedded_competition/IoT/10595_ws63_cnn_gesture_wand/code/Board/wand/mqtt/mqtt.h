#ifndef __MQTT_H__
#define __MQTT_H__

#include "errcode.h"

// MQTT设置
#define SERVER_IP_ADDR "192.168.3.24:1883"
#define SERVER_IP_PORT 1883
#define CLIENT_ID "wand"

// MQTT主题设置
#define CONTROL_TOPIC "wand/#"                                   // 控制主题
#define HA_STATE_TOPIC "homeassistant/sensor/gesture_wand/state" // HA 状态主题
#define HA_CONFIG_TOPIC                                                        \
  "homeassistant/sensor/gesture_wand/config" // HA 状态主题
#define HA_NAME "Gesture Wand"
#define HA_VALUE_TEMPLATE "{{ value_json.gesture }}"
#define HA_JSON_ATTRIBUTES_TOPIC HA_VALUE_TEMPLATE
#define HA_UNIQUE_ID "wand001ae"

int mqtt_subscribe(const char *topic);

int mqtt_publish(const char *topic, char *payload);

errcode_t mqtt_reconnect(void);

errcode_t mqtt_connect(void);

void ha_mqtt_load_state_payload(char *payload, int lenPayload,
                                const char *gesture);

/**
 * @brief 配置 HomeAssitant 的 MQTT 自动发现 payload
 *
 * @param payload
 * @param lenPayload
 */
void ha_mqtt_load_config_payload(char *payload, int lenPayload);

#endif // __MQTT_H__