#include "bsp_init.h"
#include "mqtt.h"
#include "cJSON.h"
#include "hal_bsp_bmps.h"

#ifdef IOT
char *g_username = "685d57097d33413cbac809dd_smarthome";
char *g_password = "01591910630aed6311a66d6352da14e4fd609546be39a792f5f268779196ff62";
#endif

uint8_t g_cmdFlag;
msg_data_t sys_msg_data = {0};
uint8_t mqtt_conn;
char g_send_buffer[512] = {0};
char g_response_id[100] = {0};

MQTTClient client;
volatile MQTTClient_deliveryToken deliveredToken;
extern int MQTTClient_init(void);

void connlost(void *context, char *cause)
{
    unused(context);
    printf("Connection lost: %s\n", cause);
}

int mqtt_subscribe(const char *topic)
{
    printf("Subscribing topic: %s\n", topic);
    int rc = MQTTClient_subscribe(client, topic, 1);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("Subscribe failed, rc=%d\n", rc);
        return rc;
    }
    return 0;
}

int mqtt_publish(const char *topic, char *msg)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int ret;

    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = 1;
    pubmsg.retained = 0;

    ret = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("mqtt publish failed, rc=%d\n", ret);
        return ret;
    }

    return MQTTCLIENT_SUCCESS;
}

void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    printf("Message with token %d delivery confirmed\n", dt);
    deliveredToken = dt;
}

void parse_after_equal(const char *input, char *output)
{
    const char *equalsign = strchr(input, '=');
    if (equalsign != NULL) {
        strcpy(output, equalsign + 1);
    }
}

int messageArrived(void *context, char *topic_name, int topic_len, MQTTClient_message *message)
{
    unused(context);
    unused(topic_len);

    printf("[Message received] Topic: %s, Payload: %s\n", topic_name, (char *)message->payload);

    cJSON *root = cJSON_Parse((char *)message->payload);
    if (root == NULL) {
        printf("JSON parse error\n");
        MQTTClient_freeMessage(&message);
        MQTTClient_free(topic_name);
        return 1;
    }

    // 获取 command_name 和 paras
    cJSON *cmd_name = cJSON_GetObjectItem(root, "command_name");
    cJSON *paras = cJSON_GetObjectItem(root, "paras");

    if (cmd_name && paras && cmd_name->type == cJSON_String) {
        const char *name = cmd_name->valuestring;
        printf("Command received: %s\n", name);

        // beep_mode 命令
        if (strcmp(name, "beep") == 0) {
            cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
            if (cmd && strcmp(cmd->valuestring, "ON") == 0) {
                sys_msg_data.beep_status = 1;
                                    sys_msg_data.manual_control_flag = 1;  // 标记手动控制

                printf("Beep turned ON\n");
set_beep_status(sys_msg_data.beep_status);  // 立即更新风扇状态

            } else {
                sys_msg_data.beep_status = 0;
                                    sys_msg_data.manual_control_flag = 1;  // 标记手动控制

                printf("Beep turned OFF\n");
            }

        } else if (strcmp(name, "fan") == 0) {
            cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
            if (cmd) {
                if (strcmp(cmd->valuestring, "ON") == 0) {
                    sys_msg_data.fanStatus = 1;
                    sys_msg_data.manual_control_flag = 1;  // 标记手动控制
                    printf("Fan turned ON manually\n");
                } else {
                    sys_msg_data.fanStatus = 0;
                    sys_msg_data.manual_control_flag = 1;  // 标记手动控制
                    printf("Fan turned OFF manually\n");
                }
                set_fan_status(sys_msg_data.fanStatus);  // 立即更新风扇状态
            } else {
                printf("Fan command missing 'cmd' parameter\n");
            }

        } else if (strcmp(name, "lamp") == 0) {
            cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
            if (cmd && strcmp(cmd->valuestring, "ON") == 0) {
                sys_msg_data.lamp_state = 1;
                                    sys_msg_data.manual_control_flag = 1;  // 标记手动控制

                printf("Lamp turned ON\n");
                set_lamp_state(sys_msg_data.lamp_state);  // 立即更新风扇状态

            } else {
                sys_msg_data.lamp_state = 0;
                                    sys_msg_data.manual_control_flag = 1;  // 标记手动控制

                printf("Lamp turned OFF\n");
            }

        } else if (strcmp(name, "servo") == 0) {
            cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
            if (cmd && strcmp(cmd->valuestring, "ON") == 0) {
                sys_msg_data.servo_status = 1;
                sys_msg_data.manual_control_flag = 1;  // 标记手动控制
                EngineTurnRight(); // 加上右转动作
                printf("SERVO turned ON\n");
                set_servo_status(sys_msg_data.servo_status);  // 立即更新舵机状态
            } else {
                sys_msg_data.servo_status = 0;
                sys_msg_data.manual_control_flag = 1;  // 标记手动控制
                EngineTurnLeft(); // 加上左转动作
                printf("SERVO turned OFF\n");
                set_servo_status(sys_msg_data.servo_status);  // 立即更新舵机状态
            }
        }

        
        else if (strcmp(name, "autoMode") == 0) {
            cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
            if (cmd && strcmp(cmd->valuestring, "ON") == 0) {
                sys_msg_data.autoMode_status = 1;
                sys_msg_data.smartControl_flag = 1;
                sys_msg_data.manual_control_flag = 0;  // 清除手动控制标志，允许自动控制
                printf("Auto mode enabled\n");
            } else {
                sys_msg_data.autoMode_status = 0;
                sys_msg_data.smartControl_flag = 0;
                printf("Auto mode disabled\n");
            }
            set_autoMode_status(sys_msg_data.autoMode_status);  // 立即更新自动模式状态


        } else if (strcmp(name, "threshold_value") == 0) {
            cJSON *ps = cJSON_GetObjectItem(paras, "ps");
            cJSON *temp = cJSON_GetObjectItem(paras, "temp");
            cJSON *als = cJSON_GetObjectItem(paras, "als");

            if (ps) {
                sys_msg_data.threshold_value.ps_threshold_value = ps->valueint;
                printf("PS threshold set to %d\n", sys_msg_data.threshold_value.ps_threshold_value);
            }
            if (temp) {
                sys_msg_data.threshold_value.temp_threshold_value = temp->valueint;
                printf("Temperature threshold set to %d\n", sys_msg_data.threshold_value.temp_threshold_value);
            }
            if (als) {
                sys_msg_data.threshold_value.als_threshold_value = als->valueint;
                printf("ALS threshold set to %d\n", sys_msg_data.threshold_value.als_threshold_value);
            }
        }
    } else {
        printf("Missing command_name or paras\n");
    }

    // 提取 request_id 用于响应 Topic
    parse_after_equal(topic_name, g_response_id);

    // 构造响应 Topic 和 Payload
    char response_topic[256] = {0};
    char response_payload[256] = {0};

    snprintf(response_topic, sizeof(response_topic),
             "$oc/devices/685d57097d33413cbac809dd_smarthome/sys/commands/response/request_id=%s",
             g_response_id);

    snprintf(response_payload, sizeof(response_payload),
             "{\"result_code\":0,\"response_name\":\"COMMAND_RESPONSE\",\"paras\":{\"result\":\"success\"}}");

    mqtt_publish(response_topic, response_payload);

    g_cmdFlag = 1;

    cJSON_Delete(root);
    memset((char *)message->payload, 0, message->payloadlen);

    return 1;
}


errcode_t mqtt_connect(void)
{
    int ret;
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;

    MQTTClient_init();

    ret = MQTTClient_create(&client, SERVER_IP_ADDR, CLIENT_ID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("Failed to create MQTT client, return code %d\n", ret);
        return ERRCODE_FAIL;
    }
    conn_opts.keepAliveInterval = KEEP_ALIVE_INTERVAL;
    conn_opts.cleansession = 1;
#ifdef IOT
    conn_opts.username = g_username;
    conn_opts.password = g_password;
#endif

    MQTTClient_setCallbacks(client, NULL, connlost, messageArrived, delivered);

    ret = MQTTClient_connect(client, &conn_opts);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("MQTT connect failed, return code %d\n", ret);
        MQTTClient_destroy(&client);
        mqtt_conn = 2;
        return ERRCODE_FAIL;
    }

    printf("MQTT connect succeeded\n");

    mqtt_conn = 1;

    // 订阅平台下发命令Topic，必须订阅才能接收命令
    ret = mqtt_subscribe(MQTT_CMDTOPIC_SUB);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("Subscribe to command topic failed\n");
        return ERRCODE_FAIL;
    }

    // 延时，确保订阅生效
    osDelay(DELAY_TIME_MS);

    return ERRCODE_SUCC;
}