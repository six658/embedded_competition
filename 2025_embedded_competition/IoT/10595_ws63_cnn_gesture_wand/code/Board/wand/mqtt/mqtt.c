#include "mqtt.h"

#include "MQTTClient.h"
#include "MQTTClientPersistence.h"
#include "app_init.h"
#include "cJSON.h"
#include "cmsis_os2.h"
#include "common_def.h"
#include "errcode.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "osal_debug.h"
#include "pinctrl.h"
#include "soc_osal.h"
#include "wifi/wifi_connect.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

osTimerId_t status_timer_id; // 状态发布定时器ID

MQTTClient client;
volatile MQTTClient_deliveryToken deliveredToken;
extern int MQTTClient_init(void);
uint8_t wifi_flag = 0;

/**
 * @brief  配置 HomeAssitant 的 MQTT 状态更新 payload
 *
 * @param payload
 * @param lenPayload
 * @param gesture
 */
void ha_mqtt_load_state_payload(char *payload, int lenPayload,
                                const char *gesture) {
  cJSON *root = cJSON_CreateObject();
  cJSON_AddStringToObject(root, "gesture", gesture);
  char *text = cJSON_Print(root);
  sprintf_s(payload, lenPayload, "%s", text);
  cJSON_free(root);
  free(text);
  return;
}

/**
 * @brief 配置 HomeAssitant 的 MQTT 自动发现 payload
 *
 * @param payload
 * @param lenPayload
 */
void ha_mqtt_load_config_payload(char *payload, int lenPayload) {
  cJSON *root = cJSON_CreateObject();
  cJSON_AddStringToObject(root, "name", HA_NAME);
  cJSON_AddStringToObject(root, "state_topic", HA_STATE_TOPIC);
  cJSON_AddStringToObject(root, "value_template", HA_VALUE_TEMPLATE);
  cJSON_AddStringToObject(root, "json_attributes_topic", HA_STATE_TOPIC);
  cJSON_AddStringToObject(root, "unique_id", HA_UNIQUE_ID);
  cJSON_AddBoolToObject(root, "force_update", 1);
  char *text = cJSON_Print(root);
  sprintf_s(payload, lenPayload, "%s", text);
  cJSON_free(root);
  free(text);
  return;
}

static void SetGPIOInRange(int min, int max, gpio_level_t level) {
  if (max < min) {
    return;
  }
  for (int gpioNum = min; gpioNum <= max; ++gpioNum) {
    // 配置引脚为普通GPIO模式
    uapi_pin_set_mode(gpioNum, HAL_PIO_FUNC_GPIO);
    // 配置GPIO为输出模式 低电平
    uapi_gpio_set_dir(gpioNum, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(gpioNum, level);
    // 配置GPIO为输出模式 高电平
    // uapi_gpio_set_dir(GPIO_13, GPIO_DIRECTION_OUTPUT);
    // uapi_gpio_set_val(GPIO_13, GPIO_LEVEL_HIGH);
  }
}

void delivered(void *context, MQTTClient_deliveryToken dt) {
  unused(context);
  deliveredToken = dt;
}

int messageArrivedUsecJSON(void *context, char *topicname, int topiclen,
                           MQTTClient_message *message) {
  unused(context);
  unused(topiclen);
  if (message == NULL || message->payload == NULL) {
    return 1;
  }
  char *payloadStr = (char *)malloc(message->payloadlen + 1);
  if (payloadStr == NULL) {
    return 1;
  }
  memcpy(payloadStr, message->payload, message->payloadlen);
  payloadStr[message->payloadlen] = '\0';
  return 1;

  cJSON *root = cJSON_Parse(payloadStr);
  cJSON *itemGestureIndex =
      cJSON_GetObjectItemCaseSensitive(root, "gesture_index");
  double gestureIndex = cJSON_GetNumberValue(itemGestureIndex);
  if (gestureIndex != (double)NAN) {
    switch ((int)gestureIndex) {
    case 0:
      break;
    case 1:
      break;
    case 2:
      break;
    case 3:
      break;
    default:
      break;
    }
  }
  free(payloadStr);
  MQTTClient_freeMessage(&message);
  MQTTClient_free(topicname);
}

int messageArrived(void *context, char *topicname, int topiclen,
                   MQTTClient_message *message) {
  unused(context);
  unused(topiclen);
  if (message == NULL || message->payload == NULL) {
    return 1;
  }
  char *payloadStr = (char *)malloc(message->payloadlen + 1);
  if (payloadStr == NULL) {
    return 1;
  }
  memcpy(payloadStr, message->payload, message->payloadlen);
  payloadStr[message->payloadlen] = '\0';
  char *actionPos = strstr(payloadStr, "\"action\"");
  if (actionPos == NULL) {
    free(payloadStr);
    return 1;
  }
  char *colonPos = strchr(actionPos, ':');
  if (colonPos == NULL) {
    free(payloadStr);
    return 1;
  }
  char *quotePos = strchr(colonPos, '\"');
  if (quotePos == NULL) {
    free(payloadStr);
    return 1;
  }
  char *actionStart = quotePos + 1;
  char *actionEnd = strchr(actionStart, '\"');
  if (actionEnd == NULL) {
    free(payloadStr);
    return 1;
  }

  int actionLen = actionEnd - actionStart;
  char *action = (char *)malloc(actionLen + 1);
  if (action == NULL) {
    free(payloadStr);
    return 1;
  }

  strncpy(action, actionStart, actionLen);
  action[actionLen] = '\0';
  if (strcmp(action, "on") == 0) {
    printf("0x0a\n");
  } else if (strcmp(action, "off") == 0) {
    printf("0x0b\n");
  } else if (strcmp(action, "toggle") == 0) {
    printf("0x0c\n");
  }
  char respTopic[100];
  sprintf(respTopic, "bearpi_pub/response/%s", action);
  mqtt_publish(respTopic, "{\"status\":\"received\"}");

  free(action);
  free(payloadStr);
  MQTTClient_freeMessage(&message);
  MQTTClient_free(topicname);
  return 1;
}

void connlost(void *context, char *cause) {
  unused(context);
  unused(cause);
}

int mqtt_subscribe(const char *topic) {
  if (!MQTTClient_isConnected(client)) {
    return MQTTCLIENT_FAILURE;
  }
  int ret = MQTTClient_subscribe(client, topic, 1);
  if (ret != MQTTCLIENT_SUCCESS) {
    return ret;
  } else {
    if (strstr(topic, "#") != NULL || strstr(topic, "+") != NULL) {
      MQTTClient_subscribe(client, "bearpi_sub/control", 1);
    }
  }
  return ret;
}

int mqtt_publish(const char *topic, char *payload) {
  MQTTClient_message pubmsg = MQTTClient_message_initializer;
  MQTTClient_deliveryToken token;
  int ret = 0;
  pubmsg.payload = payload;
  pubmsg.payloadlen = (int)strlen(payload);
  pubmsg.qos = 1;
  pubmsg.retained = 0;
  ret = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
  if (ret != MQTTCLIENT_SUCCESS) {
    printf("mqtt_publish failed\r\n");
  } else {
    MQTTClient_waitForCompletion(client, token, 5000);
  }
  return ret;
}

void discovery_publish_callback(void *argument) {
  unused(argument);
  char payload[256] = {0};
  ha_mqtt_load_config_payload(payload, sizeof(payload));
  osal_printk("publish to MQTT HA discovery topic...\n");
  mqtt_publish(HA_CONFIG_TOPIC, payload);
}

errcode_t mqtt_reconnect(void) {
  int ret;
  MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
  conn_opts.keepAliveInterval = 60;
  conn_opts.cleansession = 1;
  conn_opts.reliable = 1;
  if ((ret = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS) {
    osal_printk("failed to connect MQTT\n");
    return ERRCODE_FAIL;
  }
  ret = mqtt_subscribe(CONTROL_TOPIC);
  if (ret != MQTTCLIENT_SUCCESS) {
    osal_printk("failed to subscribe MQTT\n");
    return ERRCODE_FAIL;
  }
  discovery_publish_callback(NULL);
  // 发送在线状态消息
  // mqtt_publish(HA_STATE_TOPIC,
  //              "{\"status\":\"online\",\"device\":\"bearpi\"}");
  return ERRCODE_SUCC;
}

errcode_t mqtt_connect(void) {
  int ret;
  MQTTClient_init();
  char uniqueClientId[50];
  sprintf(uniqueClientId, "%s_%ld", CLIENT_ID, (long)osKernelGetTickCount());

  ret = MQTTClient_create(&client, SERVER_IP_ADDR, uniqueClientId,
                          MQTTCLIENT_PERSISTENCE_NONE, NULL);
  if (ret != MQTTCLIENT_SUCCESS) {
    osal_printk("failed to create MQTTClient\n");
    return ERRCODE_FAIL;
  }
  MQTTClient_setCallbacks(client, NULL, connlost, messageArrived, delivered);

  if (mqtt_reconnect() != ERRCODE_SUCC) {

    MQTTClient_destroy(&client);
    return ERRCODE_FAIL;
  }
  osTimerAttr_t timer_attr = {.name = "StatusTimer"};
  status_timer_id = osTimerNew(discovery_publish_callback, osTimerPeriodic,
                               NULL, &timer_attr);
  if (status_timer_id != NULL) {
    osTimerStart(status_timer_id, 10000);
  }

  return ERRCODE_SUCC;
}

void mqtt_init_task(const char *argument) {
  unused(argument);
  wifi_connect();
  osDelay(1000);
  if (mqtt_connect() != ERRCODE_SUCC) {
    return;
  }
  while (1) {
    if (!MQTTClient_isConnected(client)) {
      mqtt_reconnect();
    }
    MQTTClient_yield();
    osDelay(1000);
  }
}
